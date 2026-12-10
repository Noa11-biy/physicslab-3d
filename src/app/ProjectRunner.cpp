#include "ProjectRunner.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "ModuleFactory.hpp"
#include "physicslab/core/Export.hpp"
#include "physicslab/core/Project.hpp"

namespace pl {

int runProjectFile(const std::string& projectPath, const std::string& outDir) {
    std::ifstream in(projectPath, std::ios::binary);
    if (!in) {
        std::fprintf(stderr, "Projet introuvable : %s\n", projectPath.c_str());
        return 2;
    }
    std::stringstream buffer;
    buffer << in.rdbuf();
    Project project;
    std::string err;
    if (!parseProject(buffer.str(), project, err)) {
        std::fprintf(stderr, "Projet invalide (%s) : %s\n", projectPath.c_str(), err.c_str());
        return 2;
    }
    if (moduleNeedsGl(project.sim)) {
        std::fprintf(stderr, "La simulation %d a besoin d'OpenGL : pas de mode sans fenêtre pour elle.\n", project.sim);
        return 2;
    }
    std::unique_ptr<SimulationModule> module = makeModule(project.sim);
    Registry* registry = module->registry();
    if (!registry) {
        std::fprintf(stderr, "La simulation %d n'a pas encore de registre de grandeurs (migrée plus tard, étape V6).\n", project.sim);
        return 2;
    }
    if (project.hasScene) {
        Scene* scene = module->scene();
        if (!scene) {
            std::fprintf(stderr, "La simulation %d n'a pas de scène de particules.\n", project.sim);
            return 2;
        }
        scene->particles = project.scene.particles;
        module->sceneEdited();
    }
    if (project.hasDiagram) {
        BlockDiagram* diagram = module->diagram();
        if (!diagram) {
            std::fprintf(stderr, "La simulation %d n'a pas de diagramme de blocs.\n", project.sim);
            return 2;
        }
        *diagram = project.diagram;
        module->diagramEdited();
    }
    const std::vector<std::string> unknown = applyParams(*registry, project);
    if (!unknown.empty()) {
        for (const std::string& id : unknown) std::fprintf(stderr, "Paramètre inconnu : %s\n", id.c_str());
        return 2;
    }

    for (int k = 0; k < project.frames; ++k) module->update(project.frame);

    std::vector<NamedSeries> series;
    for (const std::string& id : project.series) {
        NamedSeries s;
        s.id = id;
        if (!registry->series(id, s.x, s.y)) {
            std::fprintf(stderr, "Courbe inconnue : %s\n", id.c_str());
            return 2;
        }
        series.push_back(std::move(s));
    }
    std::string scalars = "id,value\n";
    char line[96];
    for (const std::string& id : project.scalars) {
        const std::optional<double> v = registry->get(id);
        if (!v) {
            std::fprintf(stderr, "Mesure inconnue : %s\n", id.c_str());
            return 2;
        }
        std::snprintf(line, sizeof line, ",%.17g\n", *v);
        scalars += id + line;
    }

    std::vector<std::pair<std::string, std::string>> tables;   // (id, contenu CSV)
    for (const std::string& id : project.tables) {
        std::vector<std::string> names;
        std::vector<std::vector<double>> cols;
        if (!registry->table(id, names, cols)) {
            std::fprintf(stderr, "Tableau inconnu : %s\n", id.c_str());
            return 2;
        }
        tables.emplace_back(id, tableToCsv(names, cols));
    }

    std::filesystem::create_directories(outDir);
    for (const auto& t : tables) std::ofstream(std::filesystem::path(outDir) / ("table_" + t.first + ".csv"), std::ios::binary) << t.second;
    std::ofstream(std::filesystem::path(outDir) / "series.csv", std::ios::binary) << seriesToCsv(series);
    std::ofstream(std::filesystem::path(outDir) / "scalars.csv", std::ios::binary) << scalars;
    std::printf("projet : %s, simulation %d, %d images de %g s, %zu courbe(s), %zu mesure(s), %zu tableau(x) -> %s\n", projectPath.c_str(), project.sim,
                project.frames, project.frame, series.size(), project.scalars.size(), tables.size(), outDir.c_str());
    return 0;
}

}  // namespace pl
