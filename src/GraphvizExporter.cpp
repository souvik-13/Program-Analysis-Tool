#include "GraphvizExporter.h"

#include <cstdlib>
#include <iostream>
#include <filesystem>

namespace cfgdom
{

    GraphvizExporter::GraphvizExporter(const std::string &outputDir)
        : OutputDir(outputDir)
    {
        // Create output directory if it doesn't exist
        std::filesystem::create_directories(outputDir);
    }

    bool GraphvizExporter::writeDOTFile(const std::string &filename,
                                        const std::string &content)
    {
        std::string fullPath = OutputDir + "/" + filename;
        std::ofstream file(fullPath);

        if (!file.is_open())
        {
            std::cerr << "Error: Could not open file for writing: " << fullPath << "\n";
            return false;
        }

        file << content;
        file.close();

        return true;
    }

    bool GraphvizExporter::exportCFG(const CFGBuilder &cfg,
                                     const std::string &filename)
    {
        std::string dotContent = cfg.exportToDOT();
        return writeDOTFile(filename, dotContent);
    }

    bool GraphvizExporter::exportDomTree(const DominatorAnalysis &dom,
                                         const std::string &filename)
    {
        std::string dotContent = dom.exportDomTreeToDOT();
        if (dotContent.empty())
        {
            std::cerr << "Error: Dominator tree not computed.\n";
            return false;
        }
        return writeDOTFile(filename, dotContent);
    }

    bool GraphvizExporter::exportPostDomTree(const DominatorAnalysis &dom,
                                             const std::string &filename)
    {
        std::string dotContent = dom.exportPostDomTreeToDOT();
        if (dotContent.empty())
        {
            std::cerr << "Error: Post-dominator tree not computed.\n";
            return false;
        }
        return writeDOTFile(filename, dotContent);
    }

    std::string GraphvizExporter::getFormatString(OutputFormat format)
    {
        switch (format)
        {
        case OutputFormat::PNG:
            return "png";
        case OutputFormat::PDF:
            return "pdf";
        case OutputFormat::SVG:
            return "svg";
        case OutputFormat::DOT:
            return "dot";
        default:
            return "png";
        }
    }

    bool GraphvizExporter::generateImage(const std::string &dotFile,
                                         OutputFormat format)
    {
        std::string formatStr = getFormatString(format);
        std::string inputPath = OutputDir + "/" + dotFile;

        // Replace .dot extension with new format extension
        std::string outputPath = inputPath;
        size_t dotPos = outputPath.rfind(".dot");
        if (dotPos != std::string::npos)
        {
            outputPath = outputPath.substr(0, dotPos) + "." + formatStr;
        }
        else
        {
            outputPath += "." + formatStr;
        }

        // Build command: dot -Tformat -o output input
        std::string command = "dot -T" + formatStr + " -o \"" + outputPath +
                              "\" \"" + inputPath + "\" 2>/dev/null";

        int result = std::system(command.c_str());

        if (result != 0)
        {
            std::cerr << "Warning: Could not generate " << formatStr
                      << " image. Is Graphviz installed?\n";
            std::cerr << "  You can install it with: sudo apt install graphviz\n";
            std::cerr << "  Or manually convert DOT files with: dot -Tpng file.dot -o file.png\n";
            return false;
        }

        return true;
    }

    bool GraphvizExporter::exportAll(const CFGBuilder &cfg,
                                     const DominatorAnalysis &dom,
                                     const std::string &funcName,
                                     bool generateImages)
    {
        bool success = true;

        // Export CFG
        std::string cfgFilename = "cfg_" + funcName + ".dot";
        if (!exportCFG(cfg, cfgFilename))
        {
            success = false;
        }
        else if (generateImages)
        {
            generateImage(cfgFilename, OutputFormat::PNG);
        }

        // Export Dominator Tree
        std::string domFilename = "domtree_" + funcName + ".dot";
        if (!exportDomTree(dom, domFilename))
        {
            success = false;
        }
        else if (generateImages)
        {
            generateImage(domFilename, OutputFormat::PNG);
        }

        // Export Post-Dominator Tree
        std::string postdomFilename = "postdomtree_" + funcName + ".dot";
        if (!exportPostDomTree(dom, postdomFilename))
        {
            success = false;
        }
        else if (generateImages)
        {
            generateImage(postdomFilename, OutputFormat::PNG);
        }

        return success;
    }

} // namespace cfgdom
