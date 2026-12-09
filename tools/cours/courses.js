// Les cours que le générateur sait fabriquer. Choix par la variable d'environnement COURSE (mecanique par défaut, ou ondes).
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
};
module.exports = { courses, current: courses[process.env.COURSE || "mecanique"] };
