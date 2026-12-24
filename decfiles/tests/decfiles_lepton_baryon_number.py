#!/usr/bin/env python3

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

# Check that every decay in DECAY_BELLE2.DEC conserves lepton and baryon number.

import re
import basf2

LEPTON_FAMILIES = {'electron': (11, 12), 'muon': (13, 14), 'tau': (15, 16)}


def count_quarks(code):
    """Return the number of quarks of a particle, zero for mesons, leptons and bosons."""
    if code <= 6:
        return 1
    first, second, third = code // 1000 % 10, code // 100 % 10, code // 10 % 10
    if first and second:
        return 3 if third else 2  # baryon or diquark
    return 0


def count(particles):
    """Add up what the particles carry: particles count as plus, antiparticles as minus."""
    totals = {'electron': 0, 'muon': 0, 'tau': 0, 'quark': 0}
    for particle in particles:
        code = abs(codes[particle])
        sign = 1 if codes[particle] > 0 else -1
        for family, members in LEPTON_FAMILIES.items():
            if code in members:
                totals[family] += sign
        totals['quark'] += sign * count_quarks(code)
    return totals


# PDG codes of all particles
codes = {}
with open(basf2.find_file('data/framework/particledb/evt.pdl')) as pdl:
    for line in pdl:
        if line.startswith('add'):
            words = line.split()
            codes[words[3]] = int(words[4])

with open(basf2.find_file('decfiles/dec/DECAY_BELLE2.DEC')) as decfile:
    text = re.sub('#.*', '', decfile.read())

for alias, name in re.findall(r'^\s*Alias\s+(\S+)\s+(\S+)', text, re.M):
    codes[alias] = codes[name]

checked = 0
violations = 0
for parent, modes in re.findall(r'^\s*Decay\s+(\S+)(.*?)^\s*Enddecay', text, re.M | re.S):
    for mode in modes.split(';'):
        # the daughters are the words between the branching fraction and the decay model
        daughters = []
        for word in mode.split()[1:]:
            if word not in codes:
                break
            daughters.append(word)
        # codes 81 to 100 are placeholders of the generators, such as the spectator quark
        if not daughters or any(81 <= abs(codes[d]) <= 100 for d in daughters):
            continue
        checked += 1
        before, after = count([parent]), count(daughters)
        for number in before:
            if before[number] != after[number]:
                print(f'{parent} -> {" ".join(daughters)}: {number} number is '
                      f'{before[number]} before and {after[number]} after the decay.')
                violations += 1

print(f'Checked {checked} decay modes.')
if violations:
    print(f'{violations} of them do not conserve lepton or baryon number.')
    exit(1)
