/**
 * CFG and Dominator Analysis Tool
 *
 * A command-line tool for analyzing LLVM IR files to compute:
 * - Control Flow Graphs (CFG)
 * - Dominator Sets
 * - Immediate Dominators (Dominator Tree)
 * - Post-Dominator Sets
 *
 *
 * Author: Souvik
 */

#include "CFGBuilder.h"
#include "DominatorAnalysis.h"
#include "GraphvizExporter.h"

#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"
#include "llvm/IRReader/IRReader.h"
#include "llvm/Support/SourceMgr.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/FileSystem.h"

#include <fstream>
#include <memory>
#include <string>

using namespace llvm;
using namespace cfgdom;

//===----------------------------------------------------------------------===//
// Command Line Options
//===----------------------------------------------------------------------===//

cl::opt<std::string> InputFilename(
    cl::Positional,
    cl::desc("<input LLVM IR file (.ll or .bc)>"),
    cl::Required);

cl::opt<std::string> OutputFilename(
    "o",
    cl::desc("Output file for text results (default: stdout)"),
    cl::value_desc("filename"),
    cl::init(""));

cl::opt<std::string> GraphOutputDir(
    "graph-dir",
    cl::desc("Directory for Graphviz output files (default: ./graphs)"),
    cl::value_desc("directory"),
    cl::init("./graphs"));

enum AnalysisTask
{
    TaskAll,
    TaskCFG,
    TaskDominators,
    TaskDomTree,
    TaskPostDom
};

cl::opt<AnalysisTask> Task(
    "task",
    cl::desc("Analysis task to perform:"),
    cl::values(
        clEnumValN(TaskAll, "all", "Perform all analyses (default)"),
        clEnumValN(TaskCFG, "cfg", "Control Flow Graph only"),
        clEnumValN(TaskDominators, "dom", "Dominator sets only"),
        clEnumValN(TaskDomTree, "domtree", "Dominator tree (immediate dominators)"),
        clEnumValN(TaskPostDom, "postdom", "Post-dominators only")),
    cl::init(TaskAll));

cl::opt<std::string> FunctionFilter(
    "function",
    cl::desc("Analyze only the specified function (default: all functions)"),
    cl::value_desc("name"),
    cl::init(""));

cl::opt<bool> GenerateGraphs(
    "graphs",
    cl::desc("Generate Graphviz DOT files and PNG images"),
    cl::init(false));

cl::opt<bool> Verbose(
    "v",
    cl::desc("Verbose output"),
    cl::init(false));

//===----------------------------------------------------------------------===//
// Analysis Runner
//===----------------------------------------------------------------------===//

class AnalysisRunner
{
private:
    std::unique_ptr<LLVMContext> Context;
    std::unique_ptr<Module> TheModule;

    CFGBuilder CFG;
    DominatorAnalysis Dom;
    GraphvizExporter Exporter;

    raw_ostream *OutStream;
    std::unique_ptr<raw_fd_ostream> FileStream;

public:
    AnalysisRunner()
        : Context(std::make_unique<LLVMContext>()),
          Exporter(GraphOutputDir),
          OutStream(&outs()) {}

    // load the LLVM IR module from .ll file
    bool loadModule(const std::string &filename)
    {
        SMDiagnostic Err;
        TheModule = parseIRFile(filename, Err, *Context);

        if (!TheModule)
        {
            Err.print("cfg-dom-analyzer", errs());
            return false;
        }

        if (Verbose)
        {
            errs() << "Loaded module: " << TheModule->getName() << "\n";
            errs() << "Functions: " << TheModule->size() << "\n\n";
        }

        return true;
    }

    bool setupOutput(const std::string &filename)
    {
        if (filename.empty())
        {
            OutStream = &outs();
            return true;
        }

        std::error_code EC;
        FileStream = std::make_unique<raw_fd_ostream>(filename, EC);

        if (EC)
        {
            errs() << "Error opening output file: " << EC.message() << "\n";
            return false;
        }

        OutStream = FileStream.get();
        return true;
    }

    void analyzeFunction(Function &F)
    {
        *OutStream << "================================================================\n";
        *OutStream << "Function: " << F.getName() << "\n";
        *OutStream << "================================================================\n\n";

        // Build CFG
        CFG.build(F);

        // Initialize dominator analysis
        Dom.initialize(CFG);

        // Perform requested analysis
        switch (Task)
        {
        case TaskCFG:
            runCFGAnalysis();
            break;

        case TaskDominators:
            runDominatorAnalysis();
            break;

        case TaskDomTree:
            runDomTreeAnalysis();
            break;

        case TaskPostDom:
            runPostDomAnalysis();
            break;

        case TaskAll:
        default:
            runAllAnalyses();
            break;
        }

        // Generate graphs if requested
        if (GenerateGraphs)
        {
            std::string funcName = F.getName().str();
            // Sanitize function name for filenames
            for (char &c : funcName)
            {
                if (!isalnum(c) && c != '_')
                    c = '_';
            }

            Exporter.exportAll(CFG, Dom, funcName, true);
            *OutStream << "\nGraphviz files generated in: " << GraphOutputDir << "/\n";
        }

        *OutStream << "\n";
    }

    void runCFGAnalysis()
    {
        CFG.printCFG(*OutStream);
    }

    void runDominatorAnalysis()
    {
        Dom.computeDominators();
        Dom.printDominators(*OutStream);
    }

    void runDomTreeAnalysis()
    {
        Dom.computeDominators();
        Dom.computeImmediateDominators();
        Dom.printImmediateDominators(*OutStream);
        Dom.printDominatorTree(*OutStream);
    }

    void runPostDomAnalysis()
    {
        Dom.computePostDominators();
        Dom.computeImmediatePostDominators();
        Dom.printPostDominators(*OutStream);
    }

    void runAllAnalyses()
    {
        // CFG
        CFG.printCFG(*OutStream);

        // Dominators
        Dom.computeAll();
        Dom.printAll(*OutStream);
    }

    void run()
    {
        if (!TheModule)
            return;

        *OutStream << "########################################################\n";
        *OutStream << "#  CFG and Dominator Analysis Report                   #\n";
        *OutStream << "#  Input: " << InputFilename << "\n";
        *OutStream << "########################################################\n\n";

        for (Function &F : *TheModule)
        {

            // Only analyze functions defined in current scope
            if (F.isDeclaration())
            {
                if (Verbose)
                {
                    errs() << "Skipping declaration: " << F.getName() << "\n";
                }
                continue;
            }

            // Apply function filter if specified
            if (!FunctionFilter.empty() && F.getName() != FunctionFilter)
            {
                continue;
            }

            analyzeFunction(F);
        }

        *OutStream << "########################################################\n";
        *OutStream << "#  Analysis Complete                                   #\n";
        *OutStream << "########################################################\n";
    }
};

//===----------------------------------------------------------------------===//
// Main Entry Point
//===----------------------------------------------------------------------===//

int main(int argc, char **argv)
{
    cl::ParseCommandLineOptions(argc, argv,
                                "CFG and Dominator Analysis Tool\n\n"
                                "This tool analyzes LLVM IR files and computes:\n"
                                "  - Control Flow Graphs (CFG)\n"
                                "  - Dominator Sets\n"
                                "  - Immediate Dominators (Dominator Tree)\n"
                                "  - Post-Dominator Sets\n\n"
                                "Example usage:\n"
                                "  cfg-dom-analyzer input.ll -task=all -o output.txt\n"
                                "  cfg-dom-analyzer input.ll -task=cfg -graphs\n"
                                "  cfg-dom-analyzer input.ll -function=main -task=domtree\n");

    AnalysisRunner Runner;

    // Load the LLVM IR module
    if (!Runner.loadModule(InputFilename))
    {
        return 1;
    }

    // Setup output stream
    if (!Runner.setupOutput(OutputFilename))
    {
        return 1;
    }

    // Run the analysis
    Runner.run();

    return 0;
}
