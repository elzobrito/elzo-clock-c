import importlib.util
import json
import tempfile
import unittest
from pathlib import Path

MODULE_PATH = Path(__file__).with_name("eclock_topics.py")
SPEC = importlib.util.spec_from_file_location("eclock_topics", MODULE_PATH)
topics_mod = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(topics_mod)


class TopicsWidgetTests(unittest.TestCase):
    def test_resolve_from_workspace_and_dir(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            conv = root / ".conversation-esaa"
            conv.mkdir()
            self.assertEqual(topics_mod.resolve_conversation_dir(str(root)), conv.resolve())
            self.assertEqual(topics_mod.resolve_conversation_dir(str(conv)), conv.resolve())

    def test_render_orders_active_before_done(self):
        data = [
            {
                "id": "TOP-001",
                "title": "Velho concluído",
                "status": "completed",
                "last_ts": "2026-07-01T10:00:00-03:00",
            },
            {
                "id": "TOP-002",
                "title": "Assunto ativo atual",
                "status": "active",
                "last_ts": "2026-07-14T12:00:00-03:00",
            },
            {
                "id": "TOP-003",
                "title": "Outro done recente",
                "status": "completed",
                "last_ts": "2026-07-10T10:00:00-03:00",
            },
        ]
        out = topics_mod.render_topics(
            data,
            {"workspace_root": "/home/user", "updated": "2026-07-14T12:00:00-03:00"},
        )
        self.assertIn("n:3 · act:1 · done:2", out)
        pos_active = out.index("TOP-002")
        pos_done_recent = out.index("TOP-003")
        pos_done_old = out.index("TOP-001")
        self.assertLess(pos_active, pos_done_recent)
        self.assertLess(pos_done_recent, pos_done_old)

    def test_load_topics_from_json(self):
        with tempfile.TemporaryDirectory() as tmp:
            conv = Path(tmp) / ".conversation-esaa"
            conv.mkdir()
            payload = {
                "schema_version": "conversation-esaa.topics.v0.1",
                "workspace_root": str(Path(tmp)),
                "updated": "2026-07-14T00:00:00-03:00",
                "topics": [
                    {
                        "id": "TOP-009",
                        "title": "Teste",
                        "status": "active",
                        "last_ts": "2026-07-14T01:00:00-03:00",
                    }
                ],
            }
            (conv / "topics.json").write_text(json.dumps(payload), encoding="utf-8")
            items, meta = topics_mod.load_topics(conv)
            self.assertEqual(len(items), 1)
            self.assertEqual(items[0]["id"], "TOP-009")
            self.assertEqual(meta["workspace_root"], str(Path(tmp)))
            text = topics_mod.render_topics(items, meta)
            self.assertIn("TOP-009 · act", text)
            self.assertIn("Teste", text)


if __name__ == "__main__":
    unittest.main()
