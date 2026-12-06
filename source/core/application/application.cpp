#include "application.hpp"
#include "core/input/input.hpp"
#include "platform/ctr/platform.hpp"
#include "platform/ctr/power_manager.hpp"
#include "poket/player_ui.hpp"

#include <algorithm>
#include <cstdio>

namespace poket::music {
namespace {

constexpr std::array<AudioCommand, 4> sources{
    AudioCommand::Tone, AudioCommand::Wav, AudioCommand::Mp3, AudioCommand::Vorbis
};

void playLibraryTrack(const Track& track, const LibraryView& library, PlayerView& view,
                      PlaybackController& controller) {
    std::vector<std::string> paths;
    std::optional<unsigned> selected;
    for (const auto& row : library.rows()) {
        if (!row.track) continue;
        if (row.track->path == track.path) selected = paths.size();
        paths.push_back(row.track->path);
    }
    if (selected) controller.start(std::move(paths), *selected);
    else controller.start({track.path}, 0);
    view.screen = Screen::Player;
    view.playerFocus = 0;
}

void activateLibrary(LibraryView& library, PlayerView& view, PlaybackController& controller) {
    if (const auto* track = library.activate()) playLibraryTrack(*track, library, view, controller);
}

void openTrackMenu(LibraryView& library, PlayerView& view) {
    const auto* track = library.focusedTrack();
    view.trackOption = track ? std::make_shared<Track>(*track) : nullptr;
    view.trackMenuFocus = track ? 0 : trackControls.size() - 1;
    view.screen = Screen::TrackMenu;
}

void openLists(PlayerView& view, bool picking) {
    view.screen = Screen::Lists;
    view.playlist.reset();
    view.history = false;
    view.pickingPlaylist = picking;
    view.itemFocus = 0;
}

void activateItem(PlayerView& view, PlaybackController& controller) {
    const auto index = view.itemFocus;
    if (index >= itemCount(view, controller)) return;
    if (view.screen == Screen::Queue) {
        controller.jump(index);
    } else if (view.history) {
        controller.start({controller.data.history[index].path}, 0);
    } else if (view.playlist) {
        controller.start(controller.data.playlists[*view.playlist].tracks, index);
    } else if (view.pickingPlaylist && view.trackOption) {
        const bool added = appendToPlaylist(controller.data.playlists, index, view.trackOption->path);
        if (added) controller.save(SavePart::Playlists);
        view.message = added ? "Added to playlist" : "Playlist capacity reached";
        view.pickingPlaylist = false;
        view.screen = Screen::Library;
        return;
    } else {
        view.playlist = index;
        view.itemFocus = 0;
        return;
    }
    view.screen = Screen::Player;
    view.playerFocus = 0;
}

void moveItem(PlayerView& view, const PlaybackController& controller, bool forward, unsigned step = 1) {
    const auto size = itemCount(view, controller);
    if (!size) {
        view.itemFocus = 0;
        return;
    }
    view.itemFocus = forward ? std::min(view.itemFocus + step, size - 1)
                             : view.itemFocus > step ? view.itemFocus - step : 0;
}

bool applyAction(Action action, PlayerView& view, AudioEngine& audio, LibraryView& library,
                 LibraryService& service, const LibraryStatus& status, PlaybackController& controller,
                 PowerManager& power) {
    if (action != Action::None) view.message = nullptr;
    if (action == Action::Confirm) {
        switch (view.screen) {
            case Screen::Player:
                action = view.playerFocus == 0 ? Action::PlayPause : Action::Stop;
                break;
            case Screen::Sources: action = sourceControls[view.sourceFocus].action; break;
            case Screen::Settings: action = settingsControls[view.settingsFocus].action; break;
            case Screen::Appearance: action = appearanceControls[view.appearanceFocus].action; break;
            case Screen::Library: activateLibrary(library, view, controller); return true;
            case Screen::TrackMenu: action = trackControls[view.trackMenuFocus].action; break;
            case Screen::Queue:
            case Screen::Lists: activateItem(view, controller); return true;
        }
    }

    switch (action) {
        case Action::Player:
            view.screen = Screen::Player;
            break;
        case Action::Back:
            if (view.screen == Screen::Library && library.back()) break;
            if (view.screen == Screen::TrackMenu || (view.screen == Screen::Lists && view.pickingPlaylist)) {
                view.pickingPlaylist = false;
                view.screen = Screen::Library;
                break;
            }
            if (view.screen == Screen::Lists && (view.playlist || view.history)) {
                openLists(view, false);
                break;
            }
            view.screen = (view.screen == Screen::Sources || view.screen == Screen::Appearance)
                ? Screen::Settings : Screen::Player;
            break;
        case Action::Library: view.screen = Screen::Library; break;
        case Action::Queue:
            view.screen = Screen::Queue;
            view.itemFocus = controller.queue.cursor();
            break;
        case Action::Lists: openLists(view, false); break;
        case Action::TrackMenu: openTrackMenu(library, view); break;
        case Action::Sources: view.screen = Screen::Sources; break;
        case Action::Settings: view.screen = Screen::Settings; break;
        case Action::Appearance:
            view.appearanceFocus = 0;
            view.screen = Screen::Appearance;
            break;
        case Action::OpenSettings:
            view.screen = (view.screen == Screen::Settings || view.screen == Screen::Appearance)
                ? Screen::Player : Screen::Settings;
            break;
        case Action::ToggleView:
            view.screen = view.screen == Screen::Player ? Screen::Library : Screen::Player;
            break;
        case Action::Up:
        case Action::Down: {
            const bool forward = action == Action::Down;
            switch (view.screen) {
                case Screen::Player:
                    view.playerFocus = moveFocus(view.playerFocus, 2, forward);
                    break;
                case Screen::Sources:
                    view.sourceFocus = moveFocus(view.sourceFocus, sources.size(), forward);
                    break;
                case Screen::Settings:
                    view.settingsFocus = moveFocus(view.settingsFocus, settingsControls.size(), forward);
                    break;
                case Screen::Appearance:
                    view.appearanceFocus = moveFocus(view.appearanceFocus, appearanceControls.size(), forward);
                    break;
                case Screen::Library: library.move(forward); break;
                case Screen::Queue:
                case Screen::Lists: moveItem(view, controller, forward); break;
                case Screen::TrackMenu:
                    view.trackMenuFocus = moveFocus(view.trackMenuFocus, trackControls.size(), forward);
                    break;
            }
            break;
        }
        case Action::PlayPause: {
            const auto playback = audio.snapshot();
            if (playback.state == AudioState::Playing || playback.state == AudioState::Paused) {
                audio.send(AudioCommand::TogglePause);
            } else if (playback.state != AudioState::Loading) {
                if (playback.file || playback.track == AudioCommand::None) {
                    if (!controller.resume()) view.screen = Screen::Library;
                } else {
                    controller.testSource(playback.track);
                }
            }
            break;
        }
        case Action::SeekBack: audio.send(AudioCommand::SeekBack); break;
        case Action::SeekForward: audio.send(AudioCommand::SeekForward); break;
        case Action::Stop: controller.stop(); break;
        case Action::PreviousTrack: controller.skip(false); break;
        case Action::NextTrack: controller.skip(true); break;
        case Action::VolumeDown: controller.changeVolume(false); break;
        case Action::VolumeUp: controller.changeVolume(true); break;
        case Action::Shuffle:
            controller.toggleShuffle();
            view.itemFocus = controller.queue.cursor();
            break;
        case Action::Repeat: controller.cycleRepeat(); break;
        case Action::Tone:
        case Action::Wav:
        case Action::Mp3:
        case Action::Vorbis:
            for (unsigned index = 0; index < sourceControls.size(); ++index) {
                if (sourceControls[index].action == action) {
                    view.sourceFocus = index;
                    controller.testSource(sources[index]);
                    view.screen = Screen::Player;
                    view.playerFocus = 0;
                    break;
                }
            }
            break;
        case Action::Theme:
            controller.data.settings.lightTheme = !controller.data.settings.lightTheme;
            controller.save(SavePart::Settings);
            break;
        case Action::Accent:
            controller.data.settings.accent = nextAccent(controller.data.settings.accent);
            controller.save(SavePart::Settings);
            break;
        case Action::Display:
            controller.data.settings.display = nextDisplay(controller.data.settings.display);
            audio.setSpectrumEnabled(controller.data.settings.display == PlayerDisplay::Spectrum);
            controller.save(SavePart::Settings);
            break;
        case Action::MusicFolder: {
            std::string root = status.library ? status.library->root : defaultMusicRoot;
            power.release();
            if (keyboard(root, "Music folder (sdmc:/...)")) {
                view.invalidRoot = !validMusicRoot(root);
                if (!view.invalidRoot) {
                    service.scan(std::move(root));
                    view.screen = Screen::Library;
                }
            }
            break;
        }
        case Action::Rescan:
            service.scan();
            view.screen = Screen::Library;
            break;
        case Action::Songs: library.open(LibraryTab::Songs); break;
        case Action::Artists: library.open(LibraryTab::Artists); break;
        case Action::Albums: library.open(LibraryTab::Albums); break;
        case Action::Folders: library.open(LibraryTab::Folders); break;
        case Action::Search: {
            view.screen = Screen::Library;
            auto query = library.query();
            power.release();
            if (keyboard(query, "Title, artist, album or filename")) library.search(std::move(query));
            break;
        }
        case Action::PreviousPage:
        case Action::NextPage:
            if (view.screen == Screen::Library) library.page(action == Action::NextPage);
            else moveItem(view, controller, action == Action::NextPage, LibraryView::pageSize);
            break;
        case Action::LidPlayback:
            controller.data.settings.playWithLidClosed = !controller.data.settings.playWithLidClosed;
            if (!controller.data.settings.playWithLidClosed) power.release();
            controller.save(SavePart::Settings);
            break;
        case Action::PreviousTab:
        case Action::NextTab:
            library.open(static_cast<LibraryTab>(moveFocus(static_cast<unsigned>(library.tab()),
                         libraryTabs.size(), action == Action::NextTab)));
            break;
        case Action::Row0:
        case Action::Row1:
        case Action::Row2:
        case Action::Row3:
            if (view.screen == Screen::Library) {
                if (library.selectVisible(static_cast<unsigned>(action) - static_cast<unsigned>(Action::Row0))) {
                    activateLibrary(library, view, controller);
                }
            } else {
                const auto row = (view.itemFocus / LibraryView::pageSize) * LibraryView::pageSize +
                                 static_cast<unsigned>(action) - static_cast<unsigned>(Action::Row0);
                if (row < itemCount(view, controller)) {
                    view.itemFocus = row;
                    if (view.screen != Screen::Queue && !view.playlist) activateItem(view, controller);
                }
            }
            break;
        case Action::Options0:
        case Action::Options1:
        case Action::Options2:
        case Action::Options3:
            if (library.selectVisible(static_cast<unsigned>(action) - static_cast<unsigned>(Action::Options0))) {
                if (library.focusedTrack()) openTrackMenu(library, view);
                else activateLibrary(library, view, controller);
            }
            break;
        case Action::PlayTrack:
            if (view.trackOption) playLibraryTrack(*view.trackOption, library, view, controller);
            break;
        case Action::AddNext:
        case Action::AddQueue:
            if (view.trackOption) {
                const bool next = action == Action::AddNext;
                const bool added = next ? controller.queue.playNext(view.trackOption->path)
                                        : controller.queue.append(view.trackOption->path);
                view.message = added ? (next ? "Queued to play next" : "Added to queue") : "Queue is full";
                view.screen = Screen::Library;
            }
            break;
        case Action::PlayQueueItem:
            if (view.screen == Screen::Queue) activateItem(view, controller);
            break;
        case Action::AddList:
            if (view.trackOption) openLists(view, true);
            break;
        case Action::NewList:
        case Action::RenameList: {
            auto& lists = controller.data.playlists;
            if (view.history || view.playlist ||
                (action == Action::RenameList && (view.pickingPlaylist || view.itemFocus >= lists.size()))) break;
            const auto index = action == Action::RenameList ? std::optional<unsigned>(view.itemFocus) : std::nullopt;
            std::string name = index ? lists[*index].name : "";
            power.release();
            if (!keyboard(name, "Playlist name")) break;
            if (!renamePlaylist(lists, index, std::move(name))) {
                view.message = "Name unavailable or playlist limit reached";
                break;
            }
            if (!index) view.itemFocus = lists.size() - 1;
            controller.save(SavePart::Playlists);
            if (view.pickingPlaylist) activateItem(view, controller);
            break;
        }
        case Action::ListPlayback:
            if (view.playlist) activateItem(view, controller);
            break;
        case Action::RemoveEntry:
        case Action::MoveEntryUp:
        case Action::MoveEntryDown:
            if (view.screen == Screen::Queue) {
                const bool down = action == Action::MoveEntryDown;
                if (controller.queue.moveUpcoming(view.itemFocus, down)) {
                    view.itemFocus = down ? view.itemFocus + 1 : view.itemFocus - 1;
                }
            } else if (view.playlist) {
                auto& list = controller.data.playlists[*view.playlist];
                if (action == Action::RemoveEntry) {
                    if (!removePlaylistTrack(list, view.itemFocus)) break;
                    if (view.itemFocus && view.itemFocus >= list.tracks.size()) --view.itemFocus;
                } else {
                    const bool down = action == Action::MoveEntryDown;
                    if (!movePlaylistTrack(list, view.itemFocus, down)) break;
                    if (down) ++view.itemFocus;
                    else --view.itemFocus;
                }
                controller.save(SavePart::Playlists);
            }
            break;
        case Action::History:
            if (!view.playlist && !view.pickingPlaylist) {
                view.history = !view.history;
                view.itemFocus = 0;
            }
            break;
        case Action::Exit: return false;
        case Action::None:
        case Action::Confirm: break;
    }
    return true;
}

bool runPlayer(PowerManager& power, PlayerData initialData) {
    PlayerUi ui;
    if (!ui.ready()) {
        return false;
    }
    LibraryService service;
    AudioEngine audio;
    StateWriter writer;
    PlaybackController controller(audio, writer, std::move(initialData));
    PlayerView view;
    audio.setSpectrumEnabled(controller.data.settings.display == PlayerDisplay::Spectrum);
    LibraryView library;
    std::shared_ptr<const Track> artworkTrack;
    u64 exitHintUntil = 0;
    for (;;) {
        if (aptShouldJumpToHome()) power.release();
        if (!aptMainLoop()) break;
        const auto now = svcGetSystemTick();
        if (aptCheckHomePressRejected()) exitHintUntil = now + 3ULL * SYSCLOCK_ARM11;
        const auto status = service.status();
        if (power.displayEnabled()) {
            library.update(status.library);
            controller.updateLibrary(status.library);
            if (!applyAction(inputAction(view), view, audio, library, service, status, controller, power)) break;
        }
        const auto playback = audio.snapshot();
        controller.update(playback);
        power.update(controller.data.settings.playWithLidClosed,
                     playback.state == AudioState::Idle,
                     playback.state == AudioState::Playing,
                     playback.state == AudioState::Loading || controller.changingTrack(playback));
        const bool display = power.displayEnabled();
        audio.setSpectrumEnabled(display && controller.data.settings.display == PlayerDisplay::Spectrum);
        if (!display) {
            svcSleepThread(20'000'000);
            continue;
        }
        view.lidSeen = power.lidSeen();
        view.sleepBlocked = power.sleepBlocked();
        view.sleepEvents = power.sleepEvents();
        view.showExitHint = now < exitHintUntil;
        const auto requestedCover = controller.data.settings.display == PlayerDisplay::Cover
            ? playback.file : nullptr;
        if (requestedCover != artworkTrack) {
            artworkTrack = requestedCover;
            service.cover(artworkTrack);
        }
        ui.draw(view, playback, library, status, service.artwork(), controller, writer.failed());
    }
    controller.checkpoint(audio.snapshot());
    audio.send(AudioCommand::Stop);
    writer.flush();
    if (writer.failed()) controller.save(SavePart::All);
    return true;
}

} // namespace

int run() {
    const HomeButtonBlock homeBlock;
    auto data = loadPlayerData(appDataRoot);
    PowerManager power(data.settings.playWithLidClosed);
    const Graphics graphics;
    if (runPlayer(power, std::move(data))) {
        return 0;
    }

    power.release();
    consoleInit(GFX_BOTTOM, nullptr);
    std::puts("Poket Music\n\nGraphics could not start.\n\n[START] Exit");
    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START) {
            break;
        }
        gspWaitForVBlank();
    }
    return 1;
}

} // namespace poket::music

