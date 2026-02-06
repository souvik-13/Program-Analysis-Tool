#ifndef DOMINATOR_ANALYSIS_H
#define DOMINATOR_ANALYSIS_H

#include "CFGBuilder.h"

#include <map>
#include <set>
#include <vector>
#include <string>

namespace cfgdom
{

    /**
     * DominatorAnalysis - Computes dominators, immediate dominators, and post-dominators
     */
    class DominatorAnalysis
    {
    public:
        using BlockSet = std::set<llvm::BasicBlock *>;
        using DomMap = std::map<llvm::BasicBlock *, BlockSet>;
        using IDomMap = std::map<llvm::BasicBlock *, llvm::BasicBlock *>;

    private:
        // Reference to CFG
        const CFGBuilder *CFG;

        // Dominator sets: Dom[B] = set of blocks that dominate B
        DomMap Dom;

        // Post-dominator sets: PostDom[B] = set of blocks that post-dominate B
        DomMap PostDom;

        // Immediate dominator: IDom[B] = the closest strict dominator of B
        IDomMap IDom;

        // Immediate post-dominator
        IDomMap IPostDom;

        // Analysis state
        bool DomComputed;
        bool PostDomComputed;
        bool IDomComputed;
        bool IPostDomComputed;

    public:
        DominatorAnalysis()
            : CFG(nullptr), DomComputed(false), PostDomComputed(false),
              IDomComputed(false), IPostDomComputed(false) {}

        /**
         * Initialize with a built CFG
         */
        void initialize(const CFGBuilder &cfg);

        /**
         * Compute dominator sets using iterative dataflow algorithm
         *
         * Dom(entry) = {entry}
         * Dom(b) = {b} ∪ ⋂ Dom(p) for all predecessors p
         */
        void computeDominators();

        /**
         * Compute immediate dominators from dominator sets
         *
         * IDom(b) = the unique strict dominator closest to b
         */
        void computeImmediateDominators();

        /**
         * Compute post-dominator sets using reverse dataflow
         *
         * PostDom(exit) = {exit}
         * PostDom(b) = {b} ∪ ⋂ PostDom(s) for all successors s
         */
        void computePostDominators();

        /**
         * Compute immediate post-dominators
         */
        void computeImmediatePostDominators();

        /**
         * Run all analyses
         */
        void computeAll();

        /**
         * Clear all computed data
         */
        void clear();

        // Accessors
        const DomMap &getDominators() const { return Dom; }
        const DomMap &getPostDominators() const { return PostDom; }
        const IDomMap &getImmediateDominators() const { return IDom; }
        const IDomMap &getImmediatePostDominators() const { return IPostDom; }

        /**
         * Check if block A dominates block B
         */
        bool dominates(llvm::BasicBlock *A, llvm::BasicBlock *B) const;

        /**
         * Check if block A post-dominates block B
         */
        bool postDominates(llvm::BasicBlock *A, llvm::BasicBlock *B) const;

        // Print functions
        void printDominators(llvm::raw_ostream &OS) const;
        void printImmediateDominators(llvm::raw_ostream &OS) const;
        void printPostDominators(llvm::raw_ostream &OS) const;
        void printDominatorTree(llvm::raw_ostream &OS) const;
        void printAll(llvm::raw_ostream &OS) const;

        // Graphviz export
        std::string exportDomTreeToDOT() const;
        std::string exportPostDomTreeToDOT() const;

    private:
        /**
         * Find immediate dominator from dominator set
         */
        llvm::BasicBlock *findImmediateDominator(llvm::BasicBlock *B,
                                                 const BlockSet &StrictDom) const;

        /**
         * Find immediate post-dominator from post-dominator set
         */
        llvm::BasicBlock *findImmediatePostDominator(llvm::BasicBlock *B,
                                                     const BlockSet &StrictPostDom) const;
    };

} // namespace cfgdom

#endif // DOMINATOR_ANALYSIS_H
