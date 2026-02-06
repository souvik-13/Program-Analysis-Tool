#ifndef GRAPHVIZ_EXPORTER_H
#define GRAPHVIZ_EXPORTER_H

#include "CFGBuilder.h"
#include "DominatorAnalysis.h"

#include <string>
#include <fstream>

namespace cfgdom
{

    /**
     * GraphvizExporter - Exports analysis results to Graphviz DOT format
     * and optionally generates PNG/PDF images
     */
    class GraphvizExporter
    {
    public:
        enum class OutputFormat
        {
            DOT,
            PNG,
            PDF,
            SVG
        };

    private:
        std::string OutputDir;

    public:
        GraphvizExporter(const std::string &outputDir = ".");

        /**
         * Export CFG to DOT file
         */
        bool exportCFG(const CFGBuilder &cfg, const std::string &filename);

        /**
         * Export Dominator Tree to DOT file
         */
        bool exportDomTree(const DominatorAnalysis &dom, const std::string &filename);

        /**
         * Export Post-Dominator Tree to DOT file
         */
        bool exportPostDomTree(const DominatorAnalysis &dom, const std::string &filename);

        /**
         * Generate image from DOT file using Graphviz
         */
        bool generateImage(const std::string &dotFile,
                           OutputFormat format = OutputFormat::PNG);

        /**
         * Export all graphs for a function
         */
        bool exportAll(const CFGBuilder &cfg,
                       const DominatorAnalysis &dom,
                       const std::string &funcName,
                       bool generateImages = true);

    private:
        bool writeDOTFile(const std::string &filename, const std::string &content);
        std::string getFormatString(OutputFormat format);
    };

} // namespace cfgdom

#endif // GRAPHVIZ_EXPORTER_H
