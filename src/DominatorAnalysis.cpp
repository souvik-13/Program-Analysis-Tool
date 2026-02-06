#include "DominatorAnalysis.h"
#include "llvm/Support/raw_ostream.h"

#include <algorithm>
#include <sstream>

namespace cfgdom
{

    void DominatorAnalysis::initialize(const CFGBuilder &cfg)
    {
        clear();
        CFG = &cfg;
    }

    void DominatorAnalysis::clear()
    {
        Dom.clear();
        PostDom.clear();
        IDom.clear();
        IPostDom.clear();
        DomComputed = false;
        PostDomComputed = false;
        IDomComputed = false;
        IPostDomComputed = false;
        CFG = nullptr;
    }

    void DominatorAnalysis::computeDominators()
    {
        if (!CFG || CFG->getBlocks().empty())
            return;

        const auto &Blocks = CFG->getBlocks();
        llvm::BasicBlock *Entry = Blocks[0]; // First block is entry

        // Create set of all blocks
        BlockSet AllBlocks(Blocks.begin(), Blocks.end());

        // Initialization phase
        // Dom(entry) = {entry}
        // Dom(b) = AllBlocks for b != entry
        for (llvm::BasicBlock *B : Blocks)
        {
            if (B == Entry)
            {
                Dom[B] = {B};
            }
            else
            {
                Dom[B] = AllBlocks;
            }
        }

        // Iterative fixed-point computation
        bool changed = true;
        int iterations = 0;

        while (changed)
        {
            changed = false;
            iterations++;

            for (llvm::BasicBlock *B : Blocks)
            {
                if (B == Entry)
                    continue;

                // NewDom = ⋂ Dom(p) for all predecessors p
                BlockSet NewDom = AllBlocks;
                BlockSet Preds = CFG->getPredecessorsOf(B);

                for (llvm::BasicBlock *P : Preds)
                {
                    BlockSet Temp;
                    std::set_intersection(
                        NewDom.begin(), NewDom.end(),
                        Dom[P].begin(), Dom[P].end(),
                        std::inserter(Temp, Temp.begin()));
                    NewDom = Temp;
                }

                // Add self: Dom(b) = {b} ∪ ⋂ Dom(p)
                NewDom.insert(B);

                // Check for change
                if (NewDom != Dom[B])
                {
                    Dom[B] = NewDom;
                    changed = true;
                }
            }
        }

        DomComputed = true;
    }

    void DominatorAnalysis::computeImmediateDominators()
    {
        if (!DomComputed)
        {
            computeDominators();
        }

        if (!CFG || CFG->getBlocks().empty())
            return;

        const auto &Blocks = CFG->getBlocks();
        llvm::BasicBlock *Entry = Blocks[0];

        for (llvm::BasicBlock *B : Blocks)
        {
            if (B == Entry)
            {
                IDom[B] = nullptr; // Entry has no immediate dominator
                continue;
            }

            // Get strict dominators: Dom(B) - {B}
            BlockSet StrictDom = Dom[B];
            StrictDom.erase(B);

            // Find immediate dominator
            IDom[B] = findImmediateDominator(B, StrictDom);
        }

        IDomComputed = true;
    }

    llvm::BasicBlock *DominatorAnalysis::findImmediateDominator(
        llvm::BasicBlock *B, const BlockSet &StrictDom) const
    {

        // The immediate dominator is the unique strict dominator that
        // does not dominate any other strict dominator

        for (llvm::BasicBlock *Candidate : StrictDom)
        {
            bool isIDom = true;

            for (llvm::BasicBlock *Other : StrictDom)
            {
                if (Other == Candidate)
                    continue;

                // If Candidate dominates Other, then Candidate is NOT the immediate dominator
                // because Other is closer to B
                if (Dom.at(Other).count(Candidate))
                {
                    isIDom = false;
                    break;
                }
            }

            if (isIDom)
            {
                return Candidate;
            }
        }

        return nullptr;
    }

    void DominatorAnalysis::computePostDominators()
    {
        if (!CFG || CFG->getBlocks().empty())
            return;

        const auto &Blocks = CFG->getBlocks();

        // Create set of all blocks
        BlockSet AllBlocks(Blocks.begin(), Blocks.end());

        // Find exit blocks (blocks with no successors)
        std::vector<llvm::BasicBlock *> ExitBlocks;
        for (llvm::BasicBlock *B : Blocks)
        {
            if (CFG->getSuccessorsOf(B).empty())
            {
                ExitBlocks.push_back(B);
            }
        }

        // Initialization phase
        // PostDom(exit) = {exit}
        // PostDom(b) = AllBlocks for other blocks
        for (llvm::BasicBlock *B : Blocks)
        {
            bool isExit = std::find(ExitBlocks.begin(), ExitBlocks.end(), B) != ExitBlocks.end();

            if (isExit)
            {
                PostDom[B] = {B};
            }
            else
            {
                PostDom[B] = AllBlocks;
            }
        }

        // Iterative fixed-point computation
        bool changed = true;
        int iterations = 0;

        while (changed)
        {
            changed = false;
            iterations++;

            for (llvm::BasicBlock *B : Blocks)
            {
                // Skip exit blocks
                if (CFG->getSuccessorsOf(B).empty())
                    continue;

                // NewPostDom = ⋂ PostDom(s) for all successors s
                BlockSet NewPostDom = AllBlocks;
                BlockSet Succs = CFG->getSuccessorsOf(B);

                for (llvm::BasicBlock *S : Succs)
                {
                    BlockSet Temp;
                    std::set_intersection(
                        NewPostDom.begin(), NewPostDom.end(),
                        PostDom[S].begin(), PostDom[S].end(),
                        std::inserter(Temp, Temp.begin()));
                    NewPostDom = Temp;
                }

                // Add self: PostDom(b) = {b} ∪ ⋂ PostDom(s)
                NewPostDom.insert(B);

                // Check for change
                if (NewPostDom != PostDom[B])
                {
                    PostDom[B] = NewPostDom;
                    changed = true;
                }
            }
        }

        PostDomComputed = true;
    }

    void DominatorAnalysis::computeImmediatePostDominators()
    {
        if (!PostDomComputed)
        {
            computePostDominators();
        }

        if (!CFG || CFG->getBlocks().empty())
            return;

        const auto &Blocks = CFG->getBlocks();

        // Find exit blocks
        std::vector<llvm::BasicBlock *> ExitBlocks;
        for (llvm::BasicBlock *B : Blocks)
        {
            if (CFG->getSuccessorsOf(B).empty())
            {
                ExitBlocks.push_back(B);
            }
        }

        for (llvm::BasicBlock *B : Blocks)
        {
            bool isExit = std::find(ExitBlocks.begin(), ExitBlocks.end(), B) != ExitBlocks.end();

            if (isExit)
            {
                IPostDom[B] = nullptr; // Exit has no immediate post-dominator
                continue;
            }

            // Get strict post-dominators: PostDom(B) - {B}
            BlockSet StrictPostDom = PostDom[B];
            StrictPostDom.erase(B);

            // Find immediate post-dominator
            IPostDom[B] = findImmediatePostDominator(B, StrictPostDom);
        }

        IPostDomComputed = true;
    }

    llvm::BasicBlock *DominatorAnalysis::findImmediatePostDominator(
        llvm::BasicBlock *B, const BlockSet &StrictPostDom) const
    {

        for (llvm::BasicBlock *Candidate : StrictPostDom)
        {
            bool isIPostDom = true;

            for (llvm::BasicBlock *Other : StrictPostDom)
            {
                if (Other == Candidate)
                    continue;

                // If Candidate post-dominates Other, then Candidate is NOT
                // the immediate post-dominator
                if (PostDom.at(Other).count(Candidate))
                {
                    isIPostDom = false;
                    break;
                }
            }

            if (isIPostDom)
            {
                return Candidate;
            }
        }

        return nullptr;
    }

    void DominatorAnalysis::computeAll()
    {
        computeDominators();
        computeImmediateDominators();
        computePostDominators();
        computeImmediatePostDominators();
    }

    bool DominatorAnalysis::dominates(llvm::BasicBlock *A, llvm::BasicBlock *B) const
    {
        if (!DomComputed)
            return false;

        auto it = Dom.find(B);
        if (it == Dom.end())
            return false;

        return it->second.count(A) > 0;
    }

    bool DominatorAnalysis::postDominates(llvm::BasicBlock *A, llvm::BasicBlock *B) const
    {
        if (!PostDomComputed)
            return false;

        auto it = PostDom.find(B);
        if (it == PostDom.end())
            return false;

        return it->second.count(A) > 0;
    }

    void DominatorAnalysis::printDominators(llvm::raw_ostream &OS) const
    {
        if (!DomComputed)
        {
            OS << "Dominators not computed.\n";
            return;
        }

        OS << "=== Dominator Sets ===\n\n";

        for (const auto &[B, DomSet] : Dom)
        {
            OS << "Dom(" << CFGBuilder::getBlockName(B) << ") = { ";
            bool first = true;
            for (llvm::BasicBlock *D : DomSet)
            {
                if (!first)
                    OS << ", ";
                OS << CFGBuilder::getBlockName(D);
                first = false;
            }
            OS << " }\n";
        }
        OS << "\n";
    }

    void DominatorAnalysis::printImmediateDominators(llvm::raw_ostream &OS) const
    {
        if (!IDomComputed)
        {
            OS << "Immediate dominators not computed.\n";
            return;
        }

        OS << "=== Immediate Dominators ===\n\n";

        for (const auto &[B, D] : IDom)
        {
            OS << "IDom(" << CFGBuilder::getBlockName(B) << ") = ";
            if (D)
            {
                OS << CFGBuilder::getBlockName(D);
            }
            else
            {
                OS << "(none - entry)";
            }
            OS << "\n";
        }
        OS << "\n";
    }

    void DominatorAnalysis::printPostDominators(llvm::raw_ostream &OS) const
    {
        if (!PostDomComputed)
        {
            OS << "Post-dominators not computed.\n";
            return;
        }

        OS << "=== Post-Dominator Sets ===\n\n";

        for (const auto &[B, PostDomSet] : PostDom)
        {
            OS << "PostDom(" << CFGBuilder::getBlockName(B) << ") = { ";
            bool first = true;
            for (llvm::BasicBlock *PD : PostDomSet)
            {
                if (!first)
                    OS << ", ";
                OS << CFGBuilder::getBlockName(PD);
                first = false;
            }
            OS << " }\n";
        }
        OS << "\n";
    }

    void DominatorAnalysis::printDominatorTree(llvm::raw_ostream &OS) const
    {
        if (!IDomComputed)
        {
            OS << "Dominator tree not computed.\n";
            return;
        }

        OS << "=== Dominator Tree ===\n\n";

        // Build children map from IDom
        std::map<llvm::BasicBlock *, std::vector<llvm::BasicBlock *>> Children;
        llvm::BasicBlock *Root = nullptr;

        for (const auto &[B, D] : IDom)
        {
            if (D == nullptr)
            {
                Root = B;
            }
            else
            {
                Children[D].push_back(B);
            }
        }

        // Print tree structure
        std::function<void(llvm::BasicBlock *, int)> printNode =
            [&](llvm::BasicBlock *B, int depth)
        {
            for (int i = 0; i < depth; i++)
                OS << "  ";
            OS << CFGBuilder::getBlockName(B) << "\n";

            auto it = Children.find(B);
            if (it != Children.end())
            {
                for (llvm::BasicBlock *Child : it->second)
                {
                    printNode(Child, depth + 1);
                }
            }
        };

        if (Root)
        {
            printNode(Root, 0);
        }
        OS << "\n";
    }

    void DominatorAnalysis::printAll(llvm::raw_ostream &OS) const
    {
        printDominators(OS);
        printImmediateDominators(OS);
        printDominatorTree(OS);
        printPostDominators(OS);
    }

    std::string DominatorAnalysis::exportDomTreeToDOT() const
    {
        if (!IDomComputed)
            return "";

        std::stringstream ss;

        std::string funcName = CFG && CFG->getFunction() ? CFG->getFunction()->getName().str() : "unknown";

        ss << "digraph DomTree_" << funcName << " {\n";
        ss << "    label=\"Dominator Tree: " << funcName << "\";\n";
        ss << "    labelloc=t;\n";
        ss << "    node [shape=box, style=filled, fillcolor=lightcoral];\n";
        ss << "    edge [color=darkred];\n\n";

        // Find root
        llvm::BasicBlock *Root = nullptr;
        for (const auto &[B, D] : IDom)
        {
            if (D == nullptr)
            {
                Root = B;
                break;
            }
        }

        // Define nodes
        for (const auto &[B, D] : IDom)
        {
            std::string name = CFGBuilder::getBlockName(B);
            ss << "    \"" << name << "\"";
            if (B == Root)
            {
                ss << " [fillcolor=lightgreen, label=\"" << name << "\\n(root)\"]";
            }
            ss << ";\n";
        }

        ss << "\n";

        // Define edges (from parent to child)
        for (const auto &[B, D] : IDom)
        {
            if (D != nullptr)
            {
                std::string childName = CFGBuilder::getBlockName(B);
                std::string parentName = CFGBuilder::getBlockName(D);
                ss << "    \"" << parentName << "\" -> \"" << childName << "\";\n";
            }
        }

        ss << "}\n";

        return ss.str();
    }

    std::string DominatorAnalysis::exportPostDomTreeToDOT() const
    {
        if (!IPostDomComputed)
            return "";

        std::stringstream ss;

        std::string funcName = CFG && CFG->getFunction() ? CFG->getFunction()->getName().str() : "unknown";

        ss << "digraph PostDomTree_" << funcName << " {\n";
        ss << "    label=\"Post-Dominator Tree: " << funcName << "\";\n";
        ss << "    labelloc=t;\n";
        ss << "    node [shape=box, style=filled, fillcolor=lightyellow];\n";
        ss << "    edge [color=darkgoldenrod];\n\n";

        // Find roots (exit blocks)
        std::vector<llvm::BasicBlock *> Roots;
        for (const auto &[B, D] : IPostDom)
        {
            if (D == nullptr)
            {
                Roots.push_back(B);
            }
        }

        // Define nodes
        for (const auto &[B, D] : IPostDom)
        {
            std::string name = CFGBuilder::getBlockName(B);
            ss << "    \"" << name << "\"";
            if (std::find(Roots.begin(), Roots.end(), B) != Roots.end())
            {
                ss << " [fillcolor=lightgreen, label=\"" << name << "\\n(exit)\"]";
            }
            ss << ";\n";
        }

        ss << "\n";

        // Define edges (from parent to child, reversed for post-dom)
        for (const auto &[B, D] : IPostDom)
        {
            if (D != nullptr)
            {
                std::string childName = CFGBuilder::getBlockName(B);
                std::string parentName = CFGBuilder::getBlockName(D);
                ss << "    \"" << parentName << "\" -> \"" << childName << "\";\n";
            }
        }

        ss << "}\n";

        return ss.str();
    }

} // namespace cfgdom
