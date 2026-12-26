#!/usr/bin/env python3
"""Compile native button lambda signatures against the production callback contract."""
# Copyright (C) 2026 ForMe.World contributors. SPDX-License-Identifier: LGPL-2.1-or-later
import pathlib
import re
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]


# Tokenize only enough C++ to locate the end of the lambda body and its call
# arguments. Braces and commas in strings/comments do not close the call.
CPP_TOKEN = re.compile(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[A-Za-z_]\w*|[^\s]')


def probe_arguments(source, signature_end):
    tokens = (m.group() for m in CPP_TOKEN.finditer(source, signature_end)
              if not m.group().startswith(('//', '/*')))
    for token in tokens:
        if token == '{':
            break
        if token in (')', ';', ','):
            raise ValueError('Missing lambda body')
    else:
        raise ValueError('Missing lambda body')
    depth = 1
    for token in tokens:
        if token == '{':
            depth += 1
        elif token == '}':
            depth -= 1
            if depth == 0:
                break
    else:
        raise ValueError('Unterminated lambda body')
    token = next(tokens, None)
    if token == ')':
        return ''
    if token == ',':
        # The actual native two-argument overload takes void* data. Preserve
        # precisely supported pointer expressions rather than fabricating a
        # pointer for an arbitrary (potentially invalid) C++ expression.
        data = next(tokens, None)
        if data in ('this', 'nullptr') and next(tokens, None) == ')':
            return ', &b' if data == 'this' else ', nullptr'
    raise ValueError('Unsupported or invalid LLButton lambda call arguments')


def check_probe_controls(prefix, directory):
    # Positive legacy overload and explicit user-data overload. The negative
    # cases must remain non-convertible, including a missing data argument.
    positives = ('b.setClickedCallback([](LLUICtrl*, const LLSD&) {});',
                 'b.setClickedCallback([](void*) {}, &b);')
    negatives = ('b.setClickedCallback([](void*) {});',
                 'b.setClickedCallback([](LLUICtrl*, const LLSD&) {}, &b);',
                 'b.setClickedCallback([](int) {}, &b);')
    probe = pathlib.Path(directory) / 'button_contract_controls.cpp'
    for case in positives + negatives:
        probe.write_text(prefix + 'void control(LLButton& b) { ' + case + ' }\n')
        result = subprocess.run(['c++', '-std=c++17', '-fsyntax-only', str(probe)], capture_output=True, text=True)
        if (result.returncode == 0) != (case in positives):
            raise RuntimeError('Native callback control unexpectedly accepted/rejected: ' + case + '\n' + result.stderr)
    assert probe_arguments(' { const char* text = "} ,"; /* } */ } , this);', 0) == ', &b'
    assert probe_arguments(' { if (true) {} } );', 0) == ''
    assert probe_arguments(' {} , nullptr);', 0) == ', nullptr'
    for invalid in (' {} , this, nullptr);', ' {} , 1);', ' {} , );'):
        try:
            probe_arguments(invalid, 0)
        except ValueError:
            pass
        else:
            raise RuntimeError('Invalid callback arity/data unexpectedly accepted')


def main():
    # Keep the actual LLUICtrl signal typedef and LLButton overload declaration.
    # A std::function-backed signal stub avoids needing the viewer's Boost package
    # before CI installs dependencies. It checks the same callable argument types.
    ctrl = (ROOT / 'indra/llui/lluictrl.h').read_text()
    button = (ROOT / 'indra/llui/llbutton.h').read_text()
    signal = re.search(r'typedef boost::signals2::signal<[^;]+> commit_signal_t;', ctrl).group()
    clicked = re.search(r'boost::signals2::connection setClickedCallback\(\s*const commit_signal_t::slot_type& cb\s*\);', button).group()
    data_type = re.search(r'typedef std::function<void\(void\*\)> button_callback_t;', button).group()
    clicked_data = re.search(r'boost::signals2::connection setClickedCallback\(\s*button_callback_t cb, void\* data\s*\);', button).group()
    prefix = '#include <functional>\nstruct LLSD {};\n'
    prefix += 'namespace boost { namespace signals2 { struct connection {}; template<class Signature> struct signal { using slot_type = std::function<Signature>; }; }}\n'
    prefix += 'struct LLUICtrl { ' + signal + ' };\nstruct LLButton : LLUICtrl { ' + data_type + ' ' + clicked + ' ' + clicked_data + ' };\n'
    declarations = []
    binding = re.compile(r'setClickedCallback\(\s*\[[^\]]*\]\s*\(([^()]*)\)')
    count = 0
    for path in sorted((ROOT / 'indra/newview').glob('*.cpp')):
        source = path.read_text()
        for match in binding.finditer(source):
            preceding = source[max(0, match.start() - 750):match.start()]
            line_prefix = preceding.rsplit('\n', 1)[-1]
            inline_button = re.search(r'(?:getChild|findChild)\s*<\s*LLButton\s*>', line_prefix)
            receiver = re.search(r'(\w+)->\s*$', preceding)
            local_button = receiver and re.search(
                r'\b' + re.escape(receiver[1]) + r'\s*=\s*(?:findChild|getChild|LLUICtrlFactory::create)\s*<\s*LLButton\s*>', preceding)
            if not inline_button and not local_button:
                continue
            count += 1
            relative = path.relative_to(ROOT).as_posix()
            line = source.count('\n', 0, match.start()) + 1
            # Only the lambda signature participates in slot conversion; capture
            # names and the GUI body are irrelevant to this compiler diagnostic.
            try:
                arguments = probe_arguments(source, match.end())
            except ValueError as exc:
                raise RuntimeError(f'{relative}:{line}: {exc}') from exc
            declarations.append(f'#line {line} "{relative}"\nvoid probe_{count}(LLButton& b) {{ b.setClickedCallback([]({match[1]}) {{}}{arguments}); }}\n')
    if not count:
        raise RuntimeError('No native LLButton lambda bindings found')
    with tempfile.TemporaryDirectory() as directory:
        check_probe_controls(prefix, directory)
        probe = pathlib.Path(directory) / 'button_callbacks.cpp'
        probe.write_text(prefix + '\n'.join(declarations))
        result = subprocess.run(['c++', '-std=c++17', '-fsyntax-only', str(probe)], capture_output=True, text=True)
        if result.returncode:
            print('Native LLButton callback signature mismatch:\n' + result.stderr, file=sys.stderr)
            return 1
    print(f'PASS {count} native button lambda signatures against LLButton/LLUICtrl declarations')
    return 0


if __name__ == '__main__':
    sys.exit(main())
