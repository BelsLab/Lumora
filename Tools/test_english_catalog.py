"""Check English lesson titles and stable UI translations against built-in sources.

Run with: python Tools/test_english_catalog.py
"""
import configparser
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]
PREFIXES = ("Desk.", "Display.", "Task.", "Tool.", "Replay.", "Book.")
LITERAL_TR = re.compile(r'\bTr\(\s*"([^"\\]+)"\s*,\s*"(?:[^"\\]|\\.)*"\s*\)')
REGISTER = re.compile(r"\bRegisterSimulation\(\s*([A-Za-z][A-Za-z0-9]*)\s*,")
PILOTS = ("FreeFall", "IdealGas")
TASK_KEYS = {"Task.Scene", "Task.Prompt", "Task.First", "Task.Second", "Task.Third", "Task.Why"}


class EnglishCatalog(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.sources = {
            p.stem: p.read_text(encoding="utf-8")
            for p in (ROOT / "Simulations").glob("*.cpp")
        }
        cls.language = configparser.ConfigParser(
            delimiters=("=",), interpolation=None, strict=True,
            empty_lines_in_values=False,
        )
        cls.language.optionxform = str
        raw = (ROOT / "Resources/Languages/en.ini").read_bytes()
        # Match Lumora::MaxLanguagePack (Framework/Data.hpp).
        if len(raw) > 1024 * 1024:
            raise ValueError("Review the language-file read limits before expanding the pack.")
        cls.language.read_string(raw.decode("utf-8"))
        cls.common = cls.language["Simulation.Common"]
        cls.desk = (ROOT / "Framework/SimulationDesk.hpp").read_text(encoding="utf-8")

    def test_all_lesson_names(self):
        self.assertTrue(self.sources)
        expected = {"General", "Simulation.Common"} | self.sources.keys()
        self.assertEqual(set(self.language.sections()), expected)
        for lesson, source in self.sources.items():
            with self.subTest(lesson=lesson):
                self.assertEqual(REGISTER.findall(source), [lesson])
                self.assertTrue(self.language[lesson]["Name"].strip())
                self.assertEqual(self.language[lesson]["@Common"], "1")

    def test_shared_stable_keys(self):
        universal = set.intersection(*(
            set(LITERAL_TR.findall(source)) for source in self.sources.values()
        ))
        keys = set(LITERAL_TR.findall(self.desk)) | universal
        expected = {key for key in keys if key.startswith(PREFIXES)}
        self.assertEqual(set(self.common), expected)
        for key in expected:
            self.assertTrue(self.common[key].strip(), key)
        self.assertTrue(TASK_KEYS.isdisjoint(self.common))

    def test_graph_primary_controls(self):
        # Source evidence for graph/table modules, not a hardcoded module count.
        primary = {"Input", "Parameter", "Result", "Curve", "Table", "Predict",
                   "Apparatus", "Page", "Reveal", "Capture", "Compare", "Question",
                   "Scan", "Reset", "Output", "Axis", "Variable"}
        graph_labels = primary | {"Data", "Argument", "Active", "Default", "Diff", "Units",
                                  "Prediction", "Measure", "CaseA", "CaseB", "Guess",
                                  "Guide", "GuessChart", "Ask"}
        covered = 0
        for lesson, source in self.sources.items():
            if primary <= set(LITERAL_TR.findall(source)):
                covered += 1
                for key in graph_labels:
                    self.assertTrue(self.language[lesson][key].strip(), (lesson, key))
        self.assertGreater(covered, 0)

    def test_quiz_navigation(self):
        controls = {"Study", "Try", "Score", "Trials", "Next", "Answer", "Run", "Back",
                    "Quiz", "Reset", "Select", "Yes", "No"}
        covered = 0
        for lesson, source in self.sources.items():
            if controls <= set(LITERAL_TR.findall(source)):
                covered += 1
                for key in controls:
                    self.assertTrue(self.language[lesson][key].strip(), (lesson, key))
        self.assertGreater(covered, 0)

    def test_pilot_static_keys_and_questions(self):
        for lesson in PILOTS:
            expected = set(LITERAL_TR.findall(self.sources[lesson])) | TASK_KEYS
            for key in expected:
                with self.subTest(lesson=lesson, key=key):
                    text = self.language[lesson].get(key) or self.common.get(key)
                    self.assertTrue(text and text.strip())


if __name__ == "__main__":
    unittest.main()
