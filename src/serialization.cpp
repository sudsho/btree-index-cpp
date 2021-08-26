// serialization.cpp -- PageStore implementation.

#include "btree/serialization.hpp"

#include <cstring>
#include <ios>
#include <stdexcept>
#include <utility>

namespace btidx::io {

namespace {

void encode_meta(Page& p, PageId root_pid, PageId free_head, PageId page_count) {
    PageHeader h{};
    h.kind = static_cast<std::uint8_t>(PageKind::Meta);
    h.used_bytes = static_cast<std::uint16_t>(sizeof(MetaPagePayload));

    MetaPagePayload m{};
    m.magic = kMagic;
    m.version = kVersion;
    m.page_size = static_cast<std::uint16_t>(kPageSize);
    m.root_pid = root_pid;
    m.free_head = free_head;
    m.page_count = page_count;

    std::memset(p.data(), 0, p.size());
    std::memcpy(p.data() + sizeof(PageHeader), &m, sizeof(m));
    h.checksum = fletcher16(p.data() + sizeof(PageHeader), kPageSize - sizeof(PageHeader));
    std::memcpy(p.data(), &h, sizeof(h));
}

}  // namespace

PageStore::~PageStore() {
    close();
}

bool PageStore::open(const std::string& path, bool create_if_missing) {
    path_ = path;
    f_.open(path, std::ios::in | std::ios::out | std::ios::binary);
    if (!f_.is_open()) {
        if (!create_if_missing) return false;
        // create empty file then re-open
        std::ofstream creator(path, std::ios::binary);
        if (!creator.is_open()) return false;
        creator.close();
        f_.open(path, std::ios::in | std::ios::out | std::ios::binary);
        if (!f_.is_open()) return false;
    }

    f_.seekg(0, std::ios::end);
    auto size = f_.tellg();
    if (size <= 0) {
        // brand new file: stamp meta page
        page_count_ = 1;
        root_pid_ = 0;
        free_head_ = 0;
        return write_meta_();
    }
    return read_meta_();
}

void PageStore::close() {
    if (f_.is_open()) {
        f_.flush();
        f_.close();
    }
}

bool PageStore::read_meta_() {
    Page p{};
    if (!read_page(0, p)) return false;
    MetaPagePayload m;
    std::memcpy(&m, p.data() + sizeof(PageHeader), sizeof(m));
    if (m.magic != kMagic || m.version != kVersion) return false;
    if (m.page_size != static_cast<std::uint16_t>(kPageSize)) return false;
    page_count_ = m.page_count;
    root_pid_ = m.root_pid;
    free_head_ = m.free_head;
    return true;
}

bool PageStore::write_meta_() {
    Page p{};
    encode_meta(p, root_pid_, free_head_, page_count_);
    f_.seekp(0, std::ios::beg);
    f_.write(reinterpret_cast<const char*>(p.data()), p.size());
    f_.flush();
    return f_.good();
}

bool PageStore::read_page(PageId pid, Page& out) {
    if (pid >= page_count_ && page_count_ > 0) return false;
    f_.clear();
    f_.seekg(static_cast<std::streamoff>(pid * kPageSize), std::ios::beg);
    if (!f_) return false;
    f_.read(reinterpret_cast<char*>(out.data()), out.size());
    auto got = f_.gcount();
    if (got != static_cast<std::streamsize>(out.size())) {
        f_.clear();
        // partial read: zero out the tail so we don't leak stale stack contents.
        std::memset(out.data() + got, 0, out.size() - static_cast<std::size_t>(got));
        return false;
    }
    f_.clear();
    PageHeader h{};
    std::memcpy(&h, out.data(), sizeof(h));
    auto cs = fletcher16(out.data() + sizeof(PageHeader), kPageSize - sizeof(PageHeader));
    return cs == h.checksum;
}

bool PageStore::write_page(PageId pid, PageKind kind, const std::uint8_t* payload,
                           std::uint16_t payload_len) {
    if (payload_len > kPageSize - sizeof(PageHeader)) return false;
    Page p{};
    PageHeader h{};
    h.kind = static_cast<std::uint8_t>(kind);
    h.used_bytes = payload_len;
    std::memcpy(p.data() + sizeof(PageHeader), payload, payload_len);
    h.checksum = fletcher16(p.data() + sizeof(PageHeader), kPageSize - sizeof(PageHeader));
    std::memcpy(p.data(), &h, sizeof(h));

    f_.clear();
    f_.seekp(static_cast<std::streamoff>(pid * kPageSize), std::ios::beg);
    f_.write(reinterpret_cast<const char*>(p.data()), p.size());
    f_.flush();
    return f_.good();
}

PageId PageStore::allocate() {
    PageId pid = page_count_++;
    // physically extend the file with a zero page so reads after this
    // don't return EOF garbage.
    Page zero{};
    f_.clear();
    f_.seekp(static_cast<std::streamoff>(pid * kPageSize), std::ios::beg);
    f_.write(reinterpret_cast<const char*>(zero.data()), zero.size());
    f_.flush();
    write_meta_();
    return pid;
}

void PageStore::set_root_pid(PageId pid) {
    root_pid_ = pid;
    write_meta_();
}

}  // namespace btidx::io
