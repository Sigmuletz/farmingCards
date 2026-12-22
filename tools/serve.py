"""Serve a folder on localhost and open it in the browser."""

import errno
import functools
import http.server
import os
import shutil
import subprocess
import sys
import webbrowser

FIRST_PORT = 8000
PORTS_TO_TRY = 20
POWERSHELL = "/mnt/c/Windows/System32/WindowsPowerShell/v1.0/powershell.exe"


class Handler(http.server.SimpleHTTPRequestHandler):
    def end_headers(self):
        # Otherwise the browser can keep showing the previous build.
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def log_request(self, code="-", size="-"):
        pass  # Only errors are worth printing.


def start_server(folder):
    handler = functools.partial(Handler, directory=folder)
    for port in range(FIRST_PORT, FIRST_PORT + PORTS_TO_TRY):
        try:
            return http.server.ThreadingHTTPServer(("127.0.0.1", port), handler)
        except OSError as error:
            if error.errno != errno.EADDRINUSE:
                raise
    sys.exit(f"Error: ports {FIRST_PORT} to {port} are all in use.")


def open_browser(url):
    try:
        if "WSL_DISTRO_NAME" in os.environ:
            powershell = shutil.which("powershell.exe") or POWERSHELL
            subprocess.Popen(
                [powershell, "-NoProfile", "-Command", f"Start-Process '{url}'"],
                stdin=subprocess.DEVNULL,
            )
        else:
            webbrowser.open(url)
    except OSError:
        pass  # The URL is printed, so it can still be opened by hand.


def main():
    server = start_server(sys.argv[1])
    url = f"http://localhost:{server.server_port}"
    print(f"\nFarming Cards is running at {url}")
    print("Close this window or press Ctrl+C to stop.", flush=True)
    open_browser(url)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
