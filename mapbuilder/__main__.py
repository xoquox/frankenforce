"""Explicit acquisition and offline compilation; never called by the game."""
import argparse
from . import compiler

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('command', choices=('fetch','build'))
args=parser.parse_args()
if args.command=='fetch':
    compiler.download()
else:
    compiler.build(compiler.cached_inputs())
