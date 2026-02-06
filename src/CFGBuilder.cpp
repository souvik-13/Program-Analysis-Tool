#include "CFGBuilder.h"
#include "llvm/Support/raw_ostream.h"

// #include <fmt/format.h>
#include <sstream>

namespace cfgdom
{

    void CFGBuilder::build(llvm::Function &F)
    {
        clear();
        CurrentFunction = &F;

        // Step 1: Collect all basic blocks
        for (llvm::BasicBlock &BB : F)
        {
            Blocks.push_back(&BB);
        }

        // Step 2: Build edges from terminator instructions
        for (llvm::BasicBlock *BB : Blocks)
        {
            // fmt::print("Analyzing block: {}\n", getBlockName(BB));

            llvm::Instruction *Term = BB->getTerminator();

            if (!Term)
                continue;

            // // prin the IR instruction for debugging
            // std::string termStr;
            // llvm::raw_string_ostream rso(termStr);
            // Term->print(rso);
            // fmt::print("  Terminator: {}\n", rso.str());
            // fmt::print("  Successors: ");

            // Get all successors from the terminator instruction
            for (unsigned i = 0; i < Term->getNumSuccessors(); ++i)
            {
                llvm::BasicBlock *Succ = Term->getSuccessor(i);

                // Add forward edge: BB -> Succ
                Successors[BB].insert(Succ);

                // Add backward edge: Succ <- BB
                Predecessors[Succ].insert(BB);
                // fmt::print("{} ", getBlockName(Succ));
            }

            // Initialize empty sets for blocks with no successors
            if (Term->getNumSuccessors() == 0)
            {
                Successors[BB]; // Creates empty set
            }
            // fmt::print("\n");
        }

        // Initialize predecessor sets for entry block
        if (!Blocks.empty())
        {
            Predecessors[Blocks[0]]; // Entry block may have no predecessors
        }
    }

    void CFGBuilder::clear()
    {
        Blocks.clear();
        Successors.clear();
        Predecessors.clear();
        CurrentFunction = nullptr;
    }

    CFGBuilder::BlockSet CFGBuilder::getSuccessorsOf(llvm::BasicBlock *BB) const
    {
        auto it = Successors.find(BB);
        if (it != Successors.end())
        {
            return it->second;
        }
        return BlockSet();
    }

    CFGBuilder::BlockSet CFGBuilder::getPredecessorsOf(llvm::BasicBlock *BB) const
    {
        auto it = Predecessors.find(BB);
        if (it != Predecessors.end())
        {
            return it->second;
        }
        return BlockSet();
    }

    std::string CFGBuilder::getBlockName(llvm::BasicBlock *BB)
    {
        if (!BB)
            return "null";

        if (BB->hasName())
        {
            return BB->getName().str();
        }

        // Generate a name based on position
        std::string name;
        llvm::raw_string_ostream rso(name);
        BB->printAsOperand(rso, false);
        return rso.str();
    }

    void CFGBuilder::printCFG(llvm::raw_ostream &OS) const
    {
        if (!CurrentFunction)
        {
            OS << "No function analyzed.\n";
            return;
        }

        OS << "=== Control Flow Graph for function: "
           << CurrentFunction->getName() << " ===\n\n";

        OS << "Basic Blocks: " << Blocks.size() << "\n\n";

        for (llvm::BasicBlock *BB : Blocks)
        {
            std::string bbName = getBlockName(BB);

            OS << "Block: " << bbName << "\n";

            // Print predecessors
            OS << "  Predecessors: ";
            auto predIt = Predecessors.find(BB);
            if (predIt != Predecessors.end() && !predIt->second.empty())
            {
                bool first = true;
                for (llvm::BasicBlock *Pred : predIt->second)
                {
                    if (!first)
                        OS << ", ";
                    OS << getBlockName(Pred);
                    first = false;
                }
            }
            else
            {
                OS << "(none - entry block)";
            }
            OS << "\n";

            // Print successors
            OS << "  Successors: ";
            auto succIt = Successors.find(BB);
            if (succIt != Successors.end() && !succIt->second.empty())
            {
                bool first = true;
                for (llvm::BasicBlock *Succ : succIt->second)
                {
                    if (!first)
                        OS << ", ";
                    OS << getBlockName(Succ);
                    first = false;
                }
            }
            else
            {
                OS << "(none - exit block)";
            }
            OS << "\n\n";
        }
    }

    std::string CFGBuilder::exportToDOT() const
    {
        std::stringstream ss;

        std::string funcName = CurrentFunction ? CurrentFunction->getName().str() : "unknown";

        ss << "digraph CFG_" << funcName << " {\n";
        ss << "    label=\"CFG: " << funcName << "\";\n";
        ss << "    labelloc=t;\n";
        ss << "    node [shape=box, style=filled, fillcolor=lightblue];\n";
        ss << "    edge [color=black];\n\n";

        // Define nodes
        for (llvm::BasicBlock *BB : Blocks)
        {
            std::string name = getBlockName(BB);
            ss << "    \"" << name << "\"";

            // Mark entry block
            if (BB == &CurrentFunction->getEntryBlock())
            {
                ss << " [fillcolor=lightgreen, label=\"" << name << "\\n(entry)\"]";
            }
            // Mark exit blocks
            else if (Successors.find(BB)->second.empty())
            {
                ss << " [fillcolor=lightyellow, label=\"" << name << "\\n(exit)\"]";
            }

            ss << ";\n";
        }

        ss << "\n";

        // Define edges
        for (llvm::BasicBlock *BB : Blocks)
        {
            std::string srcName = getBlockName(BB);
            auto succIt = Successors.find(BB);

            if (succIt != Successors.end())
            {
                for (llvm::BasicBlock *Succ : succIt->second)
                {
                    std::string dstName = getBlockName(Succ);
                    ss << "    \"" << srcName << "\" -> \"" << dstName << "\";\n";
                }
            }
        }

        ss << "}\n";

        return ss.str();
    }

} // namespace cfgdom
