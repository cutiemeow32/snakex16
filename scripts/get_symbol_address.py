#!/usr/bin/env python3
import os
from os import path
import io
import sys
import argparse

class Symbol:
    type: str
    address: int
    name: str
    orig: str
    def __init__(self, input: str) -> None:
        split = input.split(" ", 2)
        self.orig = input
        self.type = split[0]
        self.address = int(split[1], base=16)
        self.name = split[2]
def revstr(input: str) -> str:
    output = ""
    for chr in reversed(input):
        output += chr
    return output
class Arguments:
    symfile: str
    sym_addr: str
    def get_address(self) -> int|None:
        sym_addr_split = [revstr(el) for el in reversed((revstr(self.sym_addr)).split("+", 2))]
        if len(sym_addr_split) == 1:
            try:
                offset = int(sym_addr_split[0], base=16)
            except:
                offset = 0
            if offset == 0:
                name = sym_addr_split[0]
            else:
                return offset
        else:
            name = sym_addr_split[0]
            try:
                offset = int(sym_addr_split[1], base=16)
            except BaseException as e:
                print(f"When getting offset: {e}", file=sys.stderr)
                print(f"Trying again reversed..", file=sys.stderr)
                name = sym_addr_split[1]
                try:
                    offset = int(sym_addr_split[0], base=16)
                except BaseException as e:
                    print(f"Failed to get offset reversed too with error {e}", file=sys.stderr)
                    print(f"Using the whole string as a symbol name, with offset 0, as a fallback..", file=sys.stderr)
                    name = self.sym_addr
                    offset = 0

        found = None
        with open(self.symfile, "rt") as f:
            for line in f.readlines():
                symbol = Symbol(line.removesuffix("\n"))
                if symbol.type.casefold() == "al".casefold():
                    #print(symbol.name)
                    if symbol.name.removeprefix(".") == name:
                        found = symbol
                        break
        if found != None:
            return found.address + offset
        else:
            return offset
scriptdir = path.realpath(path.dirname(__file__))
repodir = path.realpath(path.dirname(scriptdir))
def parse_hex(input: str) -> int:
    return int(input, base=16)
P = argparse.ArgumentParser()
P.add_argument("symfile", type=str, help="Symbol file to search")
P.add_argument("sym_addr", type=str, help="Symbol and/or address. If both, start with symbol name and separate with '+'")
A: Arguments = P.parse_args(namespace=Arguments())

print("%06X" % A.get_address() or 0)