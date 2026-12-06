#include "poket/library_view.hpp"

#include <algorithm>
#include <map>

namespace poket::music {
namespace {

std::string artistKey(const Track& track) { return foldText(track.artist); }

std::string albumKey(const Track& track) {
    return track.album.empty() ? std::string{} : foldText(track.album) + "\n" + artistKey(track);
}

} // namespace

void LibraryView::update(std::shared_ptr<const MusicLibrary> library) {
    if (library_ == library) return;
    // Clear rows holding references before releasing the old snapshot.
    rows_.clear();
    library_ = std::move(library);
    grouped_ = false;
    groupLabel_.clear();
    folder_ = library_ ? library_->root : std::string{};
    rebuild();
}

void LibraryView::open(LibraryTab tab) {
    tab_ = tab;
    grouped_ = false;
    groupLabel_.clear();
    folder_ = library_ ? library_->root : std::string{};
    rebuild();
}

void LibraryView::search(std::string query) {
    query_ = std::move(query);
    open(LibraryTab::Search);
}

bool LibraryView::back() {
    if (grouped_) {
        grouped_ = false;
        groupLabel_.clear();
    } else if (library_ && tab_ == LibraryTab::Folders && folder_ != library_->root) {
        folder_ = parentFolder(folder_);
    } else {
        return false;
    }
    rebuild();
    return true;
}

const Track* LibraryView::activate() {
    if (rows_.empty()) return nullptr;
    const auto& row = rows_[focus_];
    if (row.track) return row.track;
    if (tab_ == LibraryTab::Folders) {
        folder_ = row.key;
    } else {
        grouped_ = true;
        groupKey_ = row.key;
        groupLabel_ = row.label;
    }
    rebuild();
    return nullptr;
}

void LibraryView::move(bool forward) {
    if (rows_.empty()) return;
    if (forward && focus_ + 1 < rows_.size()) ++focus_;
    if (!forward && focus_ > 0) --focus_;
}

void LibraryView::page(bool forward) {
    if (rows_.empty()) return;
    if (forward) focus_ = std::min<unsigned>(first() + pageSize, rows_.size() - 1);
    else focus_ = first() >= pageSize ? first() - pageSize : 0;
}

bool LibraryView::selectVisible(unsigned row) {
    const auto index = first() + row;
    if (row >= pageSize || index >= rows_.size()) return false;
    focus_ = index;
    return true;
}

void LibraryView::rebuild() {
    focus_ = 0;
    rows_.clear();
    if (!library_) return;
    if ((tab_ == LibraryTab::Artists || tab_ == LibraryTab::Albums) && !grouped_) {
        std::map<std::string, LibraryRow> groups;
        for (const auto& track : library_->tracks) {
            if (tab_ == LibraryTab::Artists) {
                const auto key = artistKey(track);
                groups.try_emplace(key, LibraryRow{track.artist.empty() ? "Unknown artist" : track.artist,
                                                  key, {}, nullptr});
            } else {
                const auto key = albumKey(track);
                groups.try_emplace(key, LibraryRow{track.album.empty() ? "Unknown album" : track.album,
                                                  key, track.album.empty() ? "" : track.artist, nullptr});
            }
        }
        for (auto& entry : groups) rows_.push_back(std::move(entry.second));
        return;
    }
    if (tab_ == LibraryTab::Folders) {
        for (const auto& folder : library_->folders) {
            if (folder != library_->root && parentFolder(folder) == folder_) {
                rows_.push_back({std::string(fileName(folder)), folder, "Folder", nullptr});
            }
        }
    }
    const auto query = foldText(query_);
    for (const auto& track : library_->tracks) {
        if (tab_ == LibraryTab::Artists && artistKey(track) != groupKey_) continue;
        if (tab_ == LibraryTab::Albums && albumKey(track) != groupKey_) continue;
        if (tab_ == LibraryTab::Folders && parentFolder(track.path) != folder_) continue;
        if (tab_ == LibraryTab::Search && foldText(track.title).find(query) == query.npos &&
            foldText(track.artist).find(query) == query.npos &&
            foldText(track.album).find(query) == query.npos &&
            foldText(fileName(track.path)).find(query) == query.npos) continue;
        rows_.push_back({tab_ == LibraryTab::Folders ? std::string(fileName(track.path)) : track.title,
                         {}, track.artist, &track});
    }
    if (tab_ == LibraryTab::Albums) {
        std::stable_sort(rows_.begin(), rows_.end(), [](const LibraryRow& a, const LibraryRow& b) {
            const auto number = [](const Track& track) { return track.number ? track.number : UINT32_MAX; };
            return number(*a.track) < number(*b.track);
        });
    }
}

} // namespace poket::music
