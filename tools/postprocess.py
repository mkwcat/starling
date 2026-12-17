#!/usr/bin/env python3

# From mkw-sp
# Copyright 2021-2023 Pablo Stebler
# SPDX-License-Identifier: MIT

# Modified for Starling


from argparse import ArgumentParser
import copy
from elftools.elf.elffile import ELFFile
import itanium_demangler
import sys


parser = ArgumentParser()
parser.add_argument('in_elf_path')
parser.add_argument('in_symbols_path')
parser.add_argument('out_symbols_path')
parser.add_argument('out_replacements_path')
args = parser.parse_args()

replaced_symbols = []
replacement_symbols = []
regular_symbols = []
undefined_symbols = []
with open(args.in_elf_path, 'rb') as elf_file:
    elf = ELFFile(elf_file)

    replacements_section_index = None
    for index, section in enumerate(elf.iter_sections()):
        if section.name == 'replacements':
            replacements_section_index = index

    symtab = elf.get_section_by_name('.symtab')

    for symbol in symtab.iter_symbols():
        symbol_type = symbol['st_info']['type']
        if symbol['st_shndx'] == 'SHN_UNDEF':
            demangled = itanium_demangler.parse(symbol.name)
            if demangled is not None:
                demangled = str(demangled)
            else:
                demangled = symbol.name
            if 'thunk_replaced_' in demangled:
                demangled = demangled.replace('thunk_replaced_', '', 1)
                replaced_symbols += [(symbol.name, demangled)]
            else:
                undefined_symbols.append(symbol.name)
        elif symbol['st_shndx'] == replacements_section_index:
            if symbol_type != 'STT_FUNC':
                continue

            replacement_symbols += [symbol.name]
        elif symbol_type == 'STT_FUNC' or symbol_type == 'STT_OBJECT':
            regular_symbols += [symbol.name]

thunk_symbols = {}
for symbol_name, demangled in replaced_symbols:
    replacement_name = None
    for other_name in replacement_symbols:
        other_demangled = itanium_demangler.parse(other_name)
        if other_demangled is not None:
            other_demangled = str(other_demangled)
        else:
            other_demangled = other_name
        if other_demangled == demangled:
            replacement_name = other_name
            break
    if replacement_name is None:
        sys.exit(f'REPLACED was used without REPLACE for symbol {symbol_name}!')
    thunk_symbols[replacement_name] = symbol_name

backup = copy.deepcopy(replacement_symbols)
external_symbols = {}
with open(args.in_symbols_path, 'r') as in_symbols_file:
    for symbol in in_symbols_file.readlines():
        if symbol.isspace():
            continue

        address, name = symbol.split()
        address = int(address, 16)

        if name in regular_symbols or name in external_symbols:
            sys.exit(f'Multiple definitions for symbol {name}!')

        if name in replacement_symbols:
            replacement_symbols.remove(name)
        elif name not in undefined_symbols:
            continue

        external_symbols[name] = address

for name in replacement_symbols:
    sys.exit(f'Attempted to REPLACE {name}, but it doesn\'t exist in symbols.txt!')
replacement_symbols = backup

# TODO: Support thunk replaced functions

counter = 0
out_replacements = '#include <ImportTypes.h>\n'
out_replacements += '\n'
for name in external_symbols:
    if name not in replacement_symbols:
        out_replacements += f'__attribute__((section("twm_imports"))) int {name}[1] = {{0x{0x80000000 | counter:08X}}};\n'
    else:
        out_replacements += f'extern int {name}[];\n'
    counter += 1

out_replacements += '\nconst TwmImportEntry TwmTable[] = {\n'

for name in external_symbols:
    twm_type = "TWM_FUNCTION_IMPORT"
    if name in replacement_symbols:
        twm_type = "TWM_FUNCTION_REPLACE"
    out_replacements += f'    {{0x{external_symbols[name]:08X}, {name}, {twm_type}}},\n'

out_replacements += '};\n\n'

out_replacements += f'int TwmTableSize = {counter};\n';

with open(args.out_replacements_path, 'w') as out_replacements_file:
    out_replacements_file.write(out_replacements)
