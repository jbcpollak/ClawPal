#!/usr/bin/env python3
"""Rebuild the case from clawpal-case.ts: the .sc design, STEP and print-ready STLs.

Needs only solidcraft-cli on PATH. Usage: python3 hardware/build.py [output folder]
"""
import json
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent


class SolidCraft:
    """A headless SolidCraft session over MCP stdio."""

    def __init__(self, folder):
        self.proc = subprocess.Popen(
            ["solidcraft-cli", "mcp", "--headless", "--allow-path", str(folder)],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
        self.next_id = 0
        self._request("initialize", {"protocolVersion": "2025-06-18", "capabilities": {},
                                     "clientInfo": {"name": "case-build", "version": "1"}})
        self._send({"jsonrpc": "2.0", "method": "notifications/initialized"})

    def _send(self, message):
        self.proc.stdin.write(json.dumps(message) + "\n")
        self.proc.stdin.flush()

    def _request(self, method, params):
        self.next_id += 1
        self._send({"jsonrpc": "2.0", "id": self.next_id, "method": method, "params": params})
        for line in self.proc.stdout:
            reply = json.loads(line)
            if reply.get("id") == self.next_id:
                if "error" in reply:
                    raise RuntimeError(reply["error"])
                return reply["result"]
        raise RuntimeError("SolidCraft exited")

    def tool(self, name, **arguments):
        result = self._request("tools/call", {"name": name, "arguments": arguments})
        text = next((c["text"] for c in result["content"] if c["type"] == "text"), "{}")
        if result.get("isError"):
            try:
                reply = json.loads(text)
                text = json.dumps({k: reply[k] for k in ("error", "failed_step") if k in reply} or reply, indent=1)
            except ValueError:
                pass
            raise RuntimeError(text)
        return json.loads(text)

    def command(self, command, **params):
        return self.tool("call_command", id=command, params=params)

    def close(self):
        self.proc.stdin.close()
        self.proc.wait(timeout=30)


def main():
    out = Path(sys.argv[1] if len(sys.argv) > 1 else HERE).resolve()
    out.mkdir(parents=True, exist_ok=True)
    cad = SolidCraft(out)
    try:
        cad.tool("run_script", source=(HERE / "clawpal-case.ts").read_text(), deltas=False)
        for body in cad.tool("measure", summary=True)["bodies"]:
            print(f"{body['name']}: {body['volume_mm3'] / 1000:.1f} cm3, closed={body['closed']}, bbox={body['bbox']}")
        cad.command("file.save_as", path=str(out / "clawpal-case.sc"), overwrite=True)
        cad.command("file.export_step", path=str(out / "clawpal-case.step"), bodies=["Front", "Back"])
        # The design's Z points at the viewer, so the bezel is turned face down for printing
        # and the back already stands on its rim. This is after the save: the .sc stays assembled.
        cad.command("solid.move", bodies=["Front"], axis=[1, 0, 0], angle="180 deg")
        for body in ("Front", "Back"):
            cad.command("file.export_stl", path=str(out / f"clawpal-case-{body.lower()}.stl"),
                        bodies=[body], chord=0.02, flat_faces="compact", curved_faces="chord")
    finally:
        cad.close()


if __name__ == "__main__":
    main()
