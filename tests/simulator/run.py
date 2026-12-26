"""Build the display simulator and run every UI check, in every look, then write the contact sheet.

    python tests/simulator/run.py

Frames go to .sim-output/frames/<look>[-printer|-pins|-noframe|-mascot-greycat|-mascot-crab] and .sim-output/frames-lyrics/<look>;
the review page is .sim-output/contact-sheet.html.
"""
import pathlib
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve().parent
OUT = HERE.parent.parent / ".sim-output"
SIM = OUT / "clawpal_sim"
LOOKS = ("crab", "studio", "crabv2", "crastudio")
CASED = ("crabv2", "crastudio")
# The looks that show a mascot, run again in builds with the grey cat and the crab.
MASCOT = ("crab", "crabv2")


def run(name, frames, *args, sim=SIM):
    frames.mkdir(parents=True, exist_ok=True)
    if subprocess.run([str(sim), str(frames), *args]).returncode:
        sys.exit(f"Simulator check failed: {name}")


def main():
    if subprocess.run([sys.executable, str(HERE / "build.py")]).returncode:
        sys.exit("Simulator build failed")
    # The look is chosen at runtime, so one build renders every theme.
    for look in LOOKS:
        run(f"{look}", OUT / "frames" / look, look)
        # The Printer and Pins apps run on their own, so the frames above stay comparable.
        run(f"{look} printer", OUT / "frames" / f"{look}-printer", look, "-", "printer")
        run(f"{look} pins", OUT / "frames" / f"{look}-pins", look, "-", "pins")
        # The Lyrics view too, so the main run's frames keep their timing.
        run(f"{look} lyrics", OUT / "frames-lyrics" / look, look, "-", "lyrics")
    # The cased looks again with their case left off.
    for look in CASED:
        run(f"{look} without its case", OUT / "frames" / f"{look}-noframe", look, "champagne", "noframe")
    for mascot in ("greycat", "crab"):
        if subprocess.run([sys.executable, str(HERE / "build.py"), "--mascot", mascot]).returncode:
            sys.exit(f"Simulator build failed with the {mascot} mascot")
        for look in MASCOT:
            run(f"{look} with the {mascot} mascot", OUT / "frames" / f"{look}-mascot-{mascot}", look, sim=OUT / f"clawpal_sim_{mascot}")
    if subprocess.run([sys.executable, str(HERE / "contact_sheet.py")]).returncode:
        sys.exit("Contact sheet failed")


if __name__ == "__main__":
    main()
