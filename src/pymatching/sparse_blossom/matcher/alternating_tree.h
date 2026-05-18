// Copyright 2022 PyMatching Contributors
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#ifndef PYMATCHING2_ALTERNATING_TREE_H
#define PYMATCHING2_ALTERNATING_TREE_H


#include "pymatching/sparse_blossom/teco/dev/pm_dev.h"
#include <vector>

#include "pymatching/sparse_blossom/arena.h"
#include "pymatching/sparse_blossom/flooder_matcher_interop/region_edge.h"

namespace pm {

class AltTreeNode;
struct GraphFillRegion;

struct AltTreeEdge {
    AltTreeNode* alt_tree_node;
    pm::CompressedEdge edge;
    PM_DEV AltTreeEdge();

    PM_DEV bool operator==(const AltTreeEdge& rhs) const;

    PM_DEV bool operator!=(const AltTreeEdge& rhs) const;

    PM_DEV AltTreeEdge(AltTreeNode* alt_tree_node, const CompressedEdge& edge);
};

template <class T, class UnaryPredicate>
PM_DEV bool unstable_erase(PM_VECTOR_OF(T, pm::caps::ALT_TREE_CHILDREN)& vec, UnaryPredicate pred);

template <class T, class UnaryPredicate>
PM_DEV inline bool unstable_erase(PM_VECTOR_OF(T, pm::caps::ALT_TREE_CHILDREN)& vec, UnaryPredicate pred) {
    auto res = pm::dev::find_if(vec.begin(), vec.end(), pred);
    if (res == vec.end())
        return false;
    if (vec.size() > 1) {
        *res = pm::dev::move(vec.back());
        vec.pop_back();
        return true;
    }
    vec.clear();
    return true;
}

template <typename T>
PM_DEV void move_append(PM_VECTOR_OF(T, pm::caps::ALT_TREE_CHILDREN)& src, PM_VECTOR_OF(T, pm::caps::ALT_TREE_CHILDREN)& dst) {
    if (dst.empty()) {
        dst = pm::dev::move(src);
    } else {
        dst.reserve(dst.size() + src.size());
        for (auto& item : src) {
            dst.push_back(pm::dev::move(item));
        }
        src.clear();
    }
}

struct AltTreePruneResult {
    PM_DEV PM_VECTOR_OF(AltTreeEdge, pm::caps::ALT_TREE_CHILDREN) orphan_edges;
    PM_DEV PM_VECTOR_OF(RegionEdge, pm::caps::SHELL_NODES_PER_REGION) pruned_path_region_edges;

    PM_DEV AltTreePruneResult(PM_VECTOR_OF(AltTreeEdge, pm::caps::ALT_TREE_CHILDREN) orphan_edges, PM_VECTOR_OF(pm::RegionEdge, pm::caps::SHELL_NODES_PER_REGION) pruned_path_region_edges);
};

/// An alternating tree is a tree with 2-colored nodes where one color grows and the other shrinks.
///
/// Additionally, an alternating tree requires that the leaves and the root are growing.
/// Additionally, it is required that each shrinking node has exactly 1 child.
///
/// These additional constraints allow an optimization used here, where each AltTreeNode is actually
/// two nodes from the alternating tree: a growing node and its single shrinking parent (the parent
/// is null for the root node).
class AltTreeNode {
   public:
    /// The shrinking node in this combined alternating tree double-node.
    GraphFillRegion* inner_region;
    /// The growing node in this combined alternating tree double-node.
    GraphFillRegion* outer_region;
    /// The edge from the shrinking region to the growing region.
    CompressedEdge inner_to_outer_edge;
    /// The edge from the shrinking region to its parent (i.e. from this double node to its parent).
    AltTreeEdge parent;
    /// The children of the growing node (i.e. the children of this double node).
    PM_DEV PM_VECTOR_OF(AltTreeEdge, pm::caps::ALT_TREE_CHILDREN) children;
    /// Ephemeral state used during algorithms.
    bool visited;

    PM_DEV AltTreeNode();
    PM_DEV AltTreeNode(
        GraphFillRegion* inner_region,
        GraphFillRegion* outer_region,
        const CompressedEdge& inner_to_outer_edge,
        const AltTreeEdge& parent,
        PM_DEV PM_VECTOR_OF(AltTreeEdge, pm::caps::ALT_TREE_CHILDREN) children);
    PM_DEV AltTreeNode(
        pm::GraphFillRegion* inner_region,
        pm::GraphFillRegion* outer_region,
        const pm::CompressedEdge& inner_to_outer_edge);
    PM_DEV AltTreeNode(pm::GraphFillRegion* outer_region);

    /// Two trees are equal if they have the same structure and they refer to the same underlying
    /// regions and have the same compressed edges.
    PM_DEV bool operator==(const AltTreeNode& rhs) const;
    PM_DEV bool operator!=(const AltTreeNode& rhs) const;

    /// Perform a tree rotation where the growing node of this double node becomes the root
    /// of the tree. The undirected edges in the underlying alternating tree do not change; only
    /// the direction of the edges (all leading away from the root) is changed.
    PM_DEV void become_root();
    /// Finds the most recent common ancestor between this node and the other node.
    ///
    /// Would be const except it uses ephemeral state to go faster.
    /// More specifically, breadcrumbs are left (by setting `visited=true`) as the
    /// tree is traversed upward from `this` and `other`. These are
    /// reset (`visited=false`) before the method completes for the
    /// common ancestor and its ancestors, but *not* reset for nodes
    /// on the paths from `this` and `other` stopping *before* ancestor.
    /// This does not affect the algorithm, as these nodes are always removed
    /// from the tree immediately after the common ancestor is found (either
    /// a blossom is formed, or the two trees shatter into matches).
    PM_DEV AltTreeNode* most_recent_common_ancestor(AltTreeNode& other);
    PM_DEV void add_child(const AltTreeEdge& child);
    PM_DEV AltTreePruneResult prune_upward_path_stopping_before(
        PM_ARENA(AltTreeNode, pm::caps::ALT_TREE_NODES_PER_MWPM)& arena, AltTreeNode* prune_parent, bool back);
    PM_DEV const AltTreeNode* find_root() const;

    /// Helper method for operator==.
    PM_DEV bool tree_equal(const pm::AltTreeNode& other) const;

    /// Lists all the nodes in the tree. Not used during the algorithm; might be useful for tests
    /// at some point.
    PM_DEV PM_VECTOR_OF(pm::AltTreeNode*, pm::caps::ALT_TREE_CHILDREN) all_nodes_in_tree();
};

}  // namespace pm

#endif  // PYMATCHING2_ALTERNATING_TREE_H
