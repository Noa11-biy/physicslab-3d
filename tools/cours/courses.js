// Les cours que le générateur sait fabriquer. Choix par la variable d'environnement COURSE (mecanique par défaut, ondes ou electro).
const courses = {
  mecanique: {
    content: "content", img: "img", suffix: "",
    chapters: ["ch1", "ch2", "ch3", "ch4", "ch5", "ch6", "ch7"],
    title: "La mécanique par la simulation",
    footer: "PhysicsLab 3D · cours de mécanique",
    subject: "Cours de mécanique à six niveaux avec exercices corrigés",
    description: "Cours compilé du domaine Mécanique de PhysicsLab 3D (modules M0 à M7)",
  },
  ondes: {
    content: "content-ondes", img: "img-ondes", suffix: "-ondes",
    chapters: ["ch1", "ch2", "ch3", "ch4", "ch5", "ch6"],
    title: "Les ondes par la simulation",
    footer: "PhysicsLab 3D · cours d\u2019ondes",
    subject: "Cours sur les ondes à six niveaux avec exercices corrigés",
    description: "Cours compilé du domaine Ondes de PhysicsLab 3D (modules O0 à O5)",
  },
  electro: {
    content: "content-electro", img: "img-electro", suffix: "-electro",
    chapters: ["ch1", "ch2", "ch3", "ch4", "ch5", "ch6", "ch7", "ch8"],
    title: "L\u2019\u00e9lectrodynamique par la simulation",
    footer: "PhysicsLab 3D \u00b7 cours d\u2019\u00e9lectrodynamique",
    subject: "Cours d\u2019\u00e9lectrodynamique \u00e0 six niveaux avec exercices corrig\u00e9s",
    description: "Cours compil\u00e9 du domaine \u00c9lectrodynamique de PhysicsLab 3D (modules E0 \u00e0 E6)",
  },
};
module.exports = { courses, current: courses[process.env.COURSE || "mecanique"] };
