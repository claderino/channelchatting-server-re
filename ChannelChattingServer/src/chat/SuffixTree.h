// ============================================================================
// SuffixTree.h — convenience include for the channel-name search tree.
// The class layout and the PDB method list live in Domain.h; implementation
// is in SuffixTree.cpp.  Add(name,id) inserts every suffix of `name` with the
// channel id, so Find(substring) returns a node whose `index` holds all
// channel ids whose names contain the substring (REPORT_chatlogic.md §12,
// disasm:L16163 Add / L16096 Find / L292055 ChannelMng::Search).
// ============================================================================
#pragma once
#include "Domain.h"
