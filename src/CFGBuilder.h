#ifndef CFG_BUILDER_H
#define CFG_BUILDER_H

#include "llvm/IR/Function.h"
#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/Instructions.h"

#include <map>
#include <set>
#include <vector>
#include <string>

namespace cfgdom
{

    /**
     * CFGBuilder - constructs Control Flow Graph from LLVM IR
     *  This class builds the CFG by analyzing the basic blocks and their
     *  terminator instructions within a given LLVM Function.
     */
    class CFGBuilder
    {
    public:
        using BlockSet = std::set<llvm::BasicBlock *>;
        using BlockVector = std::vector<llvm::BasicBlock *>;
        using EdgeMap = std::map<llvm::BasicBlock *, BlockSet>;

    private:
        // List of all basic blocks in order
        BlockVector Blocks;

        // Successor map: BB -> set of successor blocks
        EdgeMap Successors;

        // Predecessor map: BB -> set of predecessor blocks
        EdgeMap Predecessors;

        // Function being analyzed
        llvm::Function *CurrentFunction;

    public:
        CFGBuilder() : CurrentFunction(nullptr) {}

        /**
         * Build CFG for the given function
         * @param F The function to analyze
         */
        void build(llvm::Function &F);

        /**
         * Clear all stored data
         */
        void clear();

        // Accessors
        const BlockVector &getBlocks() const { return Blocks; }
        const EdgeMap &getSuccessors() const { return Successors; }
        const EdgeMap &getPredecessors() const { return Predecessors; }

        BlockSet getSuccessorsOf(llvm::BasicBlock *BB) const;
        BlockSet getPredecessorsOf(llvm::BasicBlock *BB) const;

        llvm::Function *getFunction() const { return CurrentFunction; }

        /**
         * Get a printable name for a basic block
         */
        static std::string getBlockName(llvm::BasicBlock *BB);

        /**
         * Print CFG to output stream
         */
        void printCFG(llvm::raw_ostream &OS) const;

        /**
         * Export CFG to DOT format for Graphviz
         */
        std::string exportToDOT() const;
    };

} // namespace cfgdom

#endif // CFG_BUILDER_H
