#!/usr/bin/env python3
"""Renders the test scenes with --vulkan and compares them with the golden images.

    scripts/testVulkan.py [--binary build/povray] [--jobs 8] [--double] [scene ...]

The golden images are of the CPU, in double precision, so equality is not
expected: `vulkanLimits.txt` has, for each scene, the greatest part of the
image (in %) that may differ in more than 8 of 255 levels, and the greatest
normalized RMSE, with the reason when they are not the usual ones.
Run from the root of the project. The images go to outputVulkan/.
"""
import argparse
import concurrent.futures
import os
import re
import subprocess
import sys

# The metrics and the rule are of VITRAL
VITRAL_HOME = os.environ.get("VITRAL_HOME", os.path.expanduser("~/VITRAL/vitral"))
sys.path.insert(0, os.path.join(VITRAL_HOME, "scripts"))
sys.dont_write_bytecode = True
import imageSimilarity

REFERENCES = "../referenceTestImages"
OUTPUT = "outputVulkan"
LIMITS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "vulkanLimits.txt")


def find_scene(scene):
    level, name = scene.split("/")
    for directory, _, files in os.walk(os.path.join("etc", level)):
        if name + ".pov" in files:
            return directory
    raise FileNotFoundError(scene)


def render(scene, binary, option):
    """Returns the error, or None, and the last lines of the log"""
    directory = find_scene(scene)
    image = os.path.abspath(os.path.join(OUTPUT, scene + ".png"))
    os.makedirs(os.path.dirname(image), exist_ok=True)
    if os.path.exists(image):
        os.remove(image)
    include = os.path.relpath("etc/include", directory)
    name = scene.split("/")[1]
    command = [binary, "+l" + include, "+i" + name + ".pov", "+o" + image, "+w1280", "+h800", "-d", "-v", "+x", option]
    result = subprocess.run(command, cwd=directory, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=600)
    log = result.stdout.decode(errors="replace")
    with open(os.path.join(OUTPUT, scene + ".log"), "w") as output:
        output.write(log)
    if result.returncode != 0:
        return "exit code %d: %s" % (result.returncode, " ".join(re.findall(r"--vulkan: .*", log))), log
    return None if os.path.exists(image) else "no image", log


def test(scene, limit, binary, option):
    error, log = render(scene, binary, option)
    if error is not None:
        return scene, False, error
    measures = imageSimilarity.measure(
        os.path.join(OUTPUT, scene + ".png"), os.path.join(REFERENCES, scene + ".tga"))
    times = " ".join(re.findall(r"(compiler [\d.]+ s|traced in [\d.]+ s)", log))
    return scene, imageSimilarity.check(measures, limit), imageSimilarity.describe(measures, limit) + "  " + times


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--binary", default="build/povray")
    parser.add_argument("--jobs", type=int, default=8)
    parser.add_argument("--double", action="store_true", help="the shaders in double precision")
    parser.add_argument("--quiet", action="store_true", help="only the failures")
    parser.add_argument("scenes", nargs="*")
    arguments = parser.parse_args()
    limits = imageSimilarity.read_limits(LIMITS)
    binary = os.path.abspath(arguments.binary)
    option = "--vulkan=double" if arguments.double else "--vulkan"
    failures = 0
    with concurrent.futures.ThreadPoolExecutor(arguments.jobs) as pool:
        jobs = [pool.submit(test, scene, limits[scene], binary, option) for scene in arguments.scenes or limits]
        for job in concurrent.futures.as_completed(jobs):
            scene, passed, text = job.result()
            failures += 0 if passed else 1
            if not passed or not arguments.quiet:
                print("%s %-18s %s" % ("pass" if passed else "FAIL", scene, text), flush=True)
    print("Test passed." if failures == 0 else "Test failed with %d issue(s)." % failures)
    return 0 if failures == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
