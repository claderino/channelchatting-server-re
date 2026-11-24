// ============================================================================
// SuffixTree.cpp — channel-name suffix search tree.
//
// Faithful to the PDB surface (Add/Remove/Find/AddIndex/RemoveIndex/CopyIndex/
// Split/Match/AddSingleString/RemoveSingleString/RemoveNode).  Internally we
// use an uncompressed suffix trie: each node holds a one-character edge label
// in `pattern`, its `next` chain is the children list, and `index` stores the
// channel ids for names ending at that node.  This is observationally
// equivalent to the original's compressed Patricia tree for the operations
// the server performs (substring search + id add/remove).
// ============================================================================
#include "SuffixTree.h"
#include <vector>

namespace
{
    wchar_t* DupOne(const wchar_t* p)
    {
        wchar_t* out = new wchar_t[2];
        out[0] = *p;
        out[1] = L'\0';
        return out;
    }
}

SuffixTree::SuffixTree() : pattern(nullptr), l(nullptr), r(nullptr), next(nullptr) {}

SuffixTree::SuffixTree(const wchar_t* p) : pattern(nullptr), l(nullptr), r(nullptr), next(nullptr)
{
    if (p && *p)
    {
        size_t n = wcslen(p);
        pattern = new wchar_t[n + 1];
        memcpy(pattern, p, (n + 1) * sizeof(wchar_t));
    }
}

SuffixTree::~SuffixTree()
{
    delete[] pattern;
    pattern = nullptr;
    SuffixTree* child = next;
    while (child)
    {
        SuffixTree* following = child->next;
        child->next = nullptr;   // detach so ~SuffixTree does not walk it twice
        delete child;
        child = following;
    }
    l = r = nullptr;
}

int SuffixTree::Match(const wchar_t* a, const wchar_t* b, int* consumed) const
{
    int i = 0;
    if (a && b)
        while (a[i] && b[i] && a[i] == b[i]) ++i;
    if (consumed) *consumed = i;
    if (!a || !a[i]) return (!b || !b[i]) ? ST_EQUAL : ST_SUB;
    if (!b || !b[i]) return ST_SUPER;
    return (a[i] < b[i]) ? ST_LESS : ST_GREATER;
}

void SuffixTree::AddIndex(int index)    { this->index.AddIndex(index); }
void SuffixTree::RemoveIndex(int index) { this->index.RemoveIndex(index); }
void SuffixTree::CopyIndex(SuffixTree* other)
{
    if (other) index.Merge(other->index);
}

SuffixTree* SuffixTree::Split(SuffixTree* node, int pos)
{
    // Uncompressed trie: a one-character label cannot be split further.
    (void)pos;
    return node;
}

void SuffixTree::AddSingleString(const wchar_t* str, int channelId)
{
    if (!str || !*str) return;
    SuffixTree* node = this;
    for (const wchar_t* p = str; *p; ++p)
    {
        SuffixTree* child = nullptr;
        for (SuffixTree* c = node->next; c; c = c->next)
        {
            if (c->pattern && c->pattern[0] == *p) { child = c; break; }
        }
        if (!child)
        {
            child = new SuffixTree();
            child->pattern = DupOne(p);
            child->next = node->next;
            node->next = child;
        }
        node = child;
    }
    node->AddIndex(channelId);
}

void SuffixTree::Add(const wchar_t* str, int channelId)
{
    if (!str) return;
    // disasm:L16163 — for every non-empty suffix of the string.
    for (const wchar_t* s = str; *s; ++s) AddSingleString(s, channelId);
}

SuffixTree* SuffixTree::RemoveNode(SuffixTree* node)
{
    if (!node) return nullptr;
    SuffixTree* nextSibling = node->next;
    delete node;
    return nextSibling;
}

void SuffixTree::RemoveSingleString(const wchar_t* str, int channelId)
{
    if (!str || !*str) return;
    std::vector<SuffixTree*> path;
    path.push_back(this);
    SuffixTree* node = this;
    for (const wchar_t* p = str; *p; ++p)
    {
        SuffixTree* child = nullptr;
        for (SuffixTree* c = node->next; c; c = c->next)
        {
            if (c->pattern && c->pattern[0] == *p) { child = c; break; }
        }
        if (!child) return;      // suffix not present
        path.push_back(child);
        node = child;
    }
    node->RemoveIndex(channelId);

    // Prune dead branches bottom-up.
    for (size_t i = path.size() - 1; i >= 1; --i)
    {
        SuffixTree* current = path[i];
        if (current->index.GetSize() != 0 || current->next != nullptr) break;
        SuffixTree* parent = path[i - 1];
        SuffixTree* prev = nullptr;
        for (SuffixTree* c = parent->next; c; c = c->next)
        {
            if (c == current)
            {
                if (prev) prev->next = current->next;
                else      parent->next = current->next;
                current->next = nullptr;
                delete current;
                break;
            }
            prev = c;
        }
    }
}

void SuffixTree::Remove(const wchar_t* str, int channelId)
{
    if (!str) return;
    for (const wchar_t* s = str; *s; ++s) RemoveSingleString(s, channelId);
}

SuffixTree* SuffixTree::Find(const wchar_t* pattern)
{
    if (!pattern) return nullptr;
    if (*pattern == L'\0') return this;    // original returns the root (disasm:L16147)
    SuffixTree* node = this;
    for (const wchar_t* p = pattern; *p; ++p)
    {
        SuffixTree* child = nullptr;
        for (SuffixTree* c = node->next; c; c = c->next)
        {
            if (c->pattern && c->pattern[0] == *p) { child = c; break; }
        }
        if (!child) return nullptr;
        node = child;
    }
    return node->index.GetSize() > 0 ? node : nullptr;
}
