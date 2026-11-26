from pathlib import Path
import re
import textwrap
import subprocess

import matplotlib
matplotlib.use("Agg")

import matplotlib.pyplot as plt
from matplotlib.backends.backend_pdf import PdfPages

docs = Path("docs")

source = docs / "background_tasks_supplement.md"
original = docs / "HEAT_MPI_C1_Background_Solutions_Reviewed.pdf"
supplement = docs / "HEAT_MPI_Background_Supplement.pdf"
final = docs / "HEAT_MPI_Background_Solutions_Complete.pdf"

text = source.read_text()

tasks = re.split(r"(?m)^## Task ", text)[1:]

assert len(tasks) == 18

figures = {
    "3.5": Path("results/plots/background_task3_5.png"),
    "6.7": Path("results/plots/stability_case1_comparison.png")
}

page_number = 0

with PdfPages(supplement) as pdf:

    def new_page(title):
        global page_number
        page_number += 1

        fig = plt.figure(figsize=(8.27, 11.69))
        fig.patch.set_facecolor("white")

        fig.text(
            0.08, 0.958,
            "HEAT MPI | Numerical Methods",
            fontsize=10,
            color="#475569"
        )

        fig.text(
            0.08, 0.919, title,
            fontsize=14,
            fontweight="bold",
            color="#17365D"
        )

        fig.add_artist(plt.Line2D(
            [0.08, 0.92], [0.895, 0.895],
            transform=fig.transFigure,
            color="#94A3B8",
            linewidth=0.8
        ))

        fig.text(
            0.08, 0.035,
            "Supplementary background solutions",
            fontsize=9,
            color="#64748B"
        )

        fig.text(
            0.92, 0.035,
            str(page_number),
            fontsize=9,
            ha="right"
        )

        return fig

    for task in tasks:

        heading, body = task.split("\n", 1)
        heading = heading.strip()
        task_id = heading.split()[0]

        lines = []

        for line in body.strip().splitlines():
            lines.extend(
                textwrap.wrap(
                    line,
                    width=80,
                    replace_whitespace=False
                ) or [""]
            )

        for start in range(0, len(lines), 48):

            title = "Task " + heading

            if start:
                title = "Task " + task_id + " (continued)"

            fig = new_page(title)

            fig.text(
                0.08, 0.87,
                "\n".join(lines[start:start+48]),
                fontsize=9.5,
                family="monospace",
                va="top",
                linespacing=1.3
            )

            pdf.savefig(fig)
            plt.close(fig)

        if task_id in figures:

            image = figures[task_id]
            assert image.is_file(), image

            fig = new_page(
                "Task " + task_id + " - Experimental figure"
            )

            ax = fig.add_axes([0.08, 0.12, 0.84, 0.72])
            ax.imshow(plt.imread(image))
            ax.axis("off")

            pdf.savefig(fig)
            plt.close(fig)

        print("Included Task", task_id)

print("Supplement saved:", supplement)

subprocess.run(
    [
        "pdfunite",
        str(original),
        str(supplement),
        str(final)
    ],
    check=True
)

print("Complete PDF saved:", final)
