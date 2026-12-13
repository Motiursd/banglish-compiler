import json
import os
import subprocess
import tempfile
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

ROOT_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
UI_DIR = os.path.abspath(os.path.dirname(__file__))
EXE_PATH = os.path.join(ROOT_DIR, "banglish_compiler.exe")


class CompilerHandler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path in ("/", "/index.html"):
            file_path = os.path.join(UI_DIR, "index.html")
            with open(file_path, "rb") as f:
                content = f.read()
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(content)))
            self.end_headers()
            self.wfile.write(content)
        else:
            self.send_response(404)
            self.end_headers()

    def do_POST(self):
        if self.path != "/api/run":
            self.send_response(404)
            self.end_headers()
            return

        length = int(self.headers.get("Content-Length", "0"))
        body = self.rfile.read(length).decode("utf-8")
        payload = json.loads(body or "{}")

        code = payload.get("code", "")
        user_input = payload.get("input", "")
        show_tokens = bool(payload.get("showTokens", False))

        if not os.path.exists(EXE_PATH):
            self._send_json({"output": "Error: banglish_compiler.exe not found in project root."})
            return

        with tempfile.TemporaryDirectory() as tmpdir:
            code_file = os.path.join(tmpdir, "program.bng")
            input_file = os.path.join(tmpdir, "input.txt")
            with open(code_file, "w", encoding="utf-8") as f:
                f.write(code)
            with open(input_file, "w", encoding="utf-8") as f:
                f.write(user_input)

            cmd = [EXE_PATH, code_file, "--input", input_file]
            if show_tokens:
                cmd.append("--tokens")

            proc = subprocess.run(cmd, capture_output=True, text=True, cwd=ROOT_DIR)
            combined = (proc.stdout or "") + (("\n" + proc.stderr) if proc.stderr else "")
            self._send_json({"output": combined.strip()})

    def _send_json(self, obj):
        raw = json.dumps(obj).encode("utf-8")
        self.send_response(200)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(raw)))
        self.end_headers()
        self.wfile.write(raw)

    def log_message(self, format, *args):
        return


if __name__ == "__main__":
    server = ThreadingHTTPServer(("127.0.0.1", 8080), CompilerHandler)
    print("Banglish Compiler IDE running at http://127.0.0.1:8080")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nServer stopped.")