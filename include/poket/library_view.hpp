#pragma once

#include <memory>
#include "poket/library.hpp"

namespace poket::music {

enum class LibraryTab { Songs, Artists, Albums, Folders, Search };

struct LibraryRow {
    std::string label;
    std::string key;
    std::string hint;
    const Track* track = nullptr;
};

class LibraryView {
public:
    static constexpr unsigned pageSize = 4;
    void update(std::shared_ptr<const MusicLibrary> library);
    void open(LibraryTab tab);
    void search(std::string query);
    bool back();
    const Track* activate();
    const Track* focusedTrack() const { return rows_.empty() ? nullptr : rows_[focus_].track; }
    void move(bool forward);
    void page(bool forward);
    bool selectVisible(unsigned row);

    LibraryTab tab() const { return tab_; }
    const std::string& query() const { return query_; }
    const std::string& folder() const { return folder_; }
    const std::string& group() const { return groupLabel_; }
    unsigned first() const { return (focus_ / pageSize) * pageSize; }
    unsigned focus() const { return focus_; }
    const std::vector<LibraryRow>& rows() const { return rows_; }

private:
    void rebuild();
    LibraryTab tab_ = LibraryTab::Songs;
    std::shared_ptr<const MusicLibrary> library_;
    std::vector<LibraryRow> rows_;
    std::string query_;
    std::string folder_;
    std::string groupKey_;
    std::string groupLabel_;
    bool grouped_ = false;
    unsigned focus_ = 0;
};

} // namespace poket::music
