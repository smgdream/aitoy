#!/usr/bin/env python3
"""Serve a directory over HTTP on 127.0.0.1."""

import argparse
import sys
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path


DEFAULT_PORT = 8000


def port_number(value):
    try:
        port = int(value, 10)
    except ValueError as exc:
        raise argparse.ArgumentTypeError("port must be an integer") from exc
    if not 1 <= port <= 65535:
        raise argparse.ArgumentTypeError("port must be between 1 and 65535")
    return port


def parse_args():
    parser = argparse.ArgumentParser(
        description="Serve a directory over HTTP on 127.0.0.1."
    )
    parser.add_argument(
        "--port",
        type=port_number,
        default=DEFAULT_PORT,
        metavar="PORT",
        help="port to listen on (default: %d)" % DEFAULT_PORT,
    )
    parser.add_argument(
        "dir",
        type=Path,
        metavar="DIR",
        help="directory to serve",
    )
    return parser.parse_args()


def main():
    args = parse_args()
    directory = args.dir.expanduser().resolve()
    if not directory.is_dir():
        print("local.py: error: not a directory: %s" % args.dir, file=sys.stderr)
        return 2

    handler = partial(SimpleHTTPRequestHandler, directory=str(directory))
    try:
        server = ThreadingHTTPServer(("127.0.0.1", args.port), handler)
    except OSError as exc:
        print(
            "local.py: error: cannot bind 127.0.0.1:%d: %s" % (args.port, exc),
            file=sys.stderr,
        )
        return 1

    port = server.server_address[1]
    print("Serving %s" % directory, flush=True)
    print("http://127.0.0.1:%d/" % port, flush=True)

    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print()
    finally:
        server.server_close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
