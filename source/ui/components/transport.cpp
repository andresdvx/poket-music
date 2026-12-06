#include "transport.hpp"

namespace poket::music {
namespace {

void stroke(float x, float y, float toX, float toY, u32 color) {
    brushStroke({x, y}, {toX, toY}, 2.2f, color);
}

void triangle(int x, int y, int direction, u32 color) {
    inkTriangle({float(x - 5 * direction), y - 7.5f}, {float(x - 4 * direction), y + 7.0f},
                {float(x + 7 * direction), y + 0.3f}, color);
}

void arrow(float x, float y, int direction, u32 color) {
    stroke(x - 3 * direction, y - 3, x, y, color);
    stroke(x - 3 * direction, y + 3, x, y, color);
}

void icon(Action action, AudioState state, int x, int y, u32 color) {
    switch (action) {
        case Action::PreviousTrack:
        case Action::NextTrack: {
            const int direction = action == Action::NextTrack ? 1 : -1;
            triangle(x - direction * 2, y, direction, color);
            const float bar = x + direction * 7.5f;
            brushStroke({bar - 0.5f, y - 7.0f}, {bar + 0.6f, y + 7.0f}, 3.1f, color);
            break;
        }
        case Action::PlayPause:
            if (state == AudioState::Playing) {
                brushStroke({x - 3.7f, y - 7.7f}, {x - 4.5f, y + 8.0f}, 4.8f, color);
                brushStroke({x + 4.7f, y - 7.0f}, {x + 3.8f, y + 7.4f}, 4.7f, color);
            } else {
                triangle(x + 1, y, 1, color);
            }
            break;
        case Action::Library:
            brushStroke({x - 7.0f, float(y)}, {x + 7.0f, y + 0.4f}, 11, color);
            brushStroke({x - 7.0f, y - 5.6f}, {x - 1.0f, y - 5.1f}, 4, color);
            break;
        case Action::VolumeUp:
            brushStroke({x + 5.5f, y - 5.4f}, {x + 5.0f, y + 5.0f}, 2.9f, color);
            [[fallthrough]];
        case Action::VolumeDown:
            brushStroke({x + 1.0f, y - 0.4f}, {x + 10.9f, y + 0.4f}, 3.0f, color);
            inkTriangle({x - 12.0f, float(y)}, {x - 4.0f, y - 8.5f}, {x - 4.4f, y + 7.8f}, color);
            brushStroke({x - 13.0f, y - 3.5f}, {x - 8.0f, y - 3.1f}, 6.5f, color);
            break;
        case Action::Shuffle:
            stroke(x - 9, y - 5, x - 5, y - 5, color);
            stroke(x - 5, y - 5, x + 5, y + 5, color);
            stroke(x + 5, y + 5, x + 9, y + 5, color);
            stroke(x - 9, y + 5, x - 5, y + 5, color);
            stroke(x - 5, y + 5, x + 5, y - 5, color);
            stroke(x + 5, y - 5, x + 9, y - 5, color);
            arrow(x + 9, y - 5, 1, color);
            arrow(x + 9, y + 5, 1, color);
            break;
        case Action::Repeat:
            stroke(x - 8, y, x - 8, y - 5, color);
            stroke(x - 8, y - 5, x + 8, y - 5, color);
            arrow(x + 8, y - 5, 1, color);
            stroke(x + 8, y, x + 8, y + 5, color);
            stroke(x + 8, y + 5, x - 8, y + 5, color);
            arrow(x - 8, y + 5, -1, color);
            break;
        default: break;
    }
}

struct TransportState {
    Action action;
    const char* label;
    bool enabled = true;
    bool active = false;
};

TransportState transportState(Action action, const char* label, const PlaybackSnapshot& playback,
                              const PlaybackController& controller) {
    const auto& queue = controller.queue;
    TransportState state{action, label};
    switch (action) {
        case Action::PlayPause:
            state.active = true;
            if (playback.state == AudioState::Playing) state.label = "Pause";
            else if (playback.state == AudioState::Paused) state.label = "Resume";
            else if (playback.state == AudioState::Loading) state.label = "Loading";
            else if (playback.track == AudioCommand::None && !queue.current() &&
                     controller.data.settings.lastPath.empty()) {
                state.label = "Browse";
                state.action = Action::Library;
            } else if (playback.track == AudioCommand::None || playback.state == AudioState::Stopped) {
                state.label = "Resume";
            }
            break;
        case Action::PreviousTrack:
        case Action::NextTrack:
            state.enabled = queue.size() && (queue.repeat() == RepeatMode::All ||
                (action == Action::PreviousTrack ? queue.cursor() > 0 : queue.cursor() + 1 < queue.size()));
            break;
        case Action::VolumeUp:
            state.enabled = controller.data.settings.volume < 100;
            break;
        case Action::VolumeDown:
            state.enabled = controller.data.settings.volume > 0;
            break;
        case Action::Shuffle:
            state.active = queue.shuffle();
            break;
        case Action::Repeat:
            state.active = queue.repeat() != RepeatMode::Off;
            if (queue.repeat() == RepeatMode::One) state.label = "Repeat 1";
            if (queue.repeat() == RepeatMode::All) state.label = "Repeat all";
            break;
        default: break;
    }
    return state;
}

} // namespace

void transportButton(const Canvas& canvas, const Palette& theme, const Control& control,
                     const PlaybackSnapshot& playback, const PlaybackController& controller, bool mini) {
    const auto state = transportState(control.action, control.label, playback, controller);
    const auto r = control.bounds;
    const int x = r.x + r.width / 2;
    const auto ink = state.active ? theme.onAccent : state.enabled ? theme.text : theme.muted;
    const auto body = state.active ? theme.accent : state.enabled ? theme.raised : theme.panel;
    Canvas::card(r, mini ? 6 : 8, theme, state.active ? tint(theme.accent, theme.text, 106) : theme.line, body);
    icon(state.action, playback.state, x, mini ? r.y + r.height / 2 : r.y + 12, ink);
    if (!mini) {
        canvas.text(state.label, x, r.y + 24, 0.44f, ink, C2D_AlignCenter, r.width - 8);
    }
}

void drawWheel(const Canvas& canvas, const Palette& theme, const PlaybackSnapshot& playback,
               const PlaybackController& controller, bool focused) {
    constexpr InkPoint centerPoint{wheelX, wheelY};
    const auto wax = tint(theme.line, theme.accent, 116);
    const auto highlight = tint(theme.raised, theme.text, 150);
    const auto shade = tint(theme.raised, theme.text, 95);
    inkDisc({wheelX + 1, wheelY + 3}, wheelRadius, theme.ink, theme.ink);
    inkDisc(centerPoint, wheelRadius, wax, theme.line);
    inkDisc(centerPoint, wheelRadius - 6, theme.ink, theme.ink);
    inkDisc(centerPoint, wheelRadius - 9, highlight, shade);

    for (int dx : {-1, 1}) {
        for (int dy : {-1, 1}) {
            const InkPoint from{wheelX + dx * 19.0f, wheelY + dy * 19.0f};
            const InkPoint to{wheelX + dx * 51.0f, wheelY + dy * 51.0f};
            brushStroke(from, to, 3.9f, theme.ink);
            brushStroke({from.x + 3, from.y}, {to.x + 1, to.y - dy * 3}, 1.35f,
                        tint(highlight, theme.accent, 74));
        }
    }
    brushStroke({wheelX - 63.0f, wheelY - 22.0f}, {wheelX - 59.0f, wheelY - 31.0f}, 1.9f, wax);
    brushStroke({wheelX - 58.0f, wheelY - 19.0f}, {wheelX - 54.0f, wheelY - 30.0f}, 1.3f, wax);
    brushStroke({wheelX + 58.0f, wheelY + 26.0f}, {wheelX + 54.0f, wheelY + 36.0f}, 1.7f, wax);
    brushStroke({wheelX + 52.0f, wheelY + 26.0f}, {wheelX + 48.0f, wheelY + 36.0f}, 1.2f, wax);

    inkDisc({wheelX + 1, wheelY + 2}, wheelCenterRadius + 3, theme.ink, theme.ink);
    inkDisc(centerPoint, wheelCenterRadius, focused ? theme.text : wax, theme.line);
    inkDisc(centerPoint, wheelCenterRadius - 2, tint(theme.accent, theme.text, 48), theme.accent);
    struct Mark { Action action; int dx; int dy; };
    constexpr std::array<Mark, 4> marks{{
        {Action::VolumeUp, 0, -54}, {Action::PreviousTrack, -55, 0},
        {Action::NextTrack, 55, 0}, {Action::VolumeDown, 0, 54},
    }};
    for (const auto& mark : marks) {
        const auto state = transportState(mark.action, "", playback, controller);
        icon(mark.action, playback.state, wheelX + mark.dx, wheelY + mark.dy,
             state.enabled ? theme.ink : tint(theme.ink, theme.muted, 146));
    }
    const auto center = transportState(Action::PlayPause, "Play", playback, controller);
    icon(center.action, playback.state, wheelX, wheelY - 7, theme.onAccent);
    canvas.text(center.label, wheelX, wheelY + 4, 0.42f, theme.onAccent, C2D_AlignCenter, 45);
}

} // namespace poket::music
