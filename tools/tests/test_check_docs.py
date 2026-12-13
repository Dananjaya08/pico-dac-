import contextlib
import io
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))

from tools import check_docs


class CheckDocsTests(unittest.TestCase):
    def run_checker(self, agents_text, copy_text):
        with tempfile.TemporaryDirectory() as temp_dir:
            root = Path(temp_dir)
            (root / ".github").mkdir()
            (root / "docs").mkdir()
            (root / "docs" / "TOOLS.md").write_text("Tools\n", encoding="utf-8")
            (root / "docs" / "WORKFLOW.md").write_text("Workflow\n", encoding="utf-8")
            (root / "AGENTS.md").write_text(agents_text, encoding="utf-8")
            (root / ".github" / "copilot-instructions.md").write_text(
                copy_text, encoding="utf-8"
            )

            output = io.StringIO()
            with patch.object(check_docs, "ROOT", root):
                with contextlib.redirect_stdout(output):
                    exit_code = check_docs.main()
            return exit_code, output.getvalue()

    def test_instruction_copy_matches_after_link_prefix_normalization(self):
        agents = (
            "[TOOLS](docs/TOOLS.md)\n"
            "[WORKFLOW](docs/WORKFLOW.md)\n"
            "One shared instruction.\n"
        )
        copy = agents.replace("(docs/", "(../docs/")

        exit_code, output = self.run_checker(agents, copy)

        self.assertEqual(exit_code, 0)
        self.assertNotIn("INSTRUCTION PARITY ERROR", output)

    def test_instruction_copy_reports_other_text_difference(self):
        agents = (
            "[TOOLS](docs/TOOLS.md)\n"
            "[WORKFLOW](docs/WORKFLOW.md)\n"
            "One shared instruction.\n"
        )
        copy = agents.replace("(docs/", "(../docs/").replace(
            "shared instruction", "changed instruction"
        )

        exit_code, output = self.run_checker(agents, copy)

        self.assertNotEqual(exit_code, 0)
        self.assertIn("INSTRUCTION PARITY ERROR", output)
        self.assertIn("-One shared instruction.", output)
        self.assertIn("+One changed instruction.", output)


if __name__ == "__main__":
    unittest.main()
