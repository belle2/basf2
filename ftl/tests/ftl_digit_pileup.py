#!/usr/bin/env python3

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

"""
Check how several hits in one FTL pixel are recorded when a double-hit resolution
is set (by default it is 0: all digits are kept and the pile-up is left to the
clustering).

Deposits that arrive closer in time than the double-hit resolution pile up into
one digit: the charges are added (up to the ADC saturation) and the digit keeps
the leading edge, the time at which the piled-up charge crosses the threshold.
Later deposits are recorded as separate digits. The FTLDigitizer applies this to
SimHits (signal and mixed background) and the FTLDigitSorter to the digits added
by the BG overlay.
"""

from array import array

import basf2
from ROOT import Belle2, std

#: double-hit resolution used in the test (ns)
DOUBLE_HIT_RESOLUTION = 1.5
#: tolerance on the digit times (ns), the FTL time resolution is 0.05 ns
TIME_TOLERANCE = 0.3
#: electrons of one typical deposit in the 30 um thick sensor
ELECTRONS = 3000
#: maximum ADC code, set in the geometry of the test
MAX_ADU_CODE = 127

#: Pixels (u, v) of the test, far apart so that no charge is shared, and their
#: deposits (time in ns, electrons)
DEPOSITS = {
    # second deposit within the resolution: one digit with the sum of the charges
    'pileup': ((10, 1), [(0.0, ELECTRONS), (0.5, ELECTRONS)]),
    # second deposit later than the resolution: two digits
    'separate': ((30, 1), [(0.0, ELECTRONS), (10.0, ELECTRONS)]),
    # small deposit below threshold first: the time is the threshold crossing, not the first deposit
    'leading_edge': ((50, 1), [(-1.0, 50), (0.0, ELECTRONS)]),
}

#: BG overlay digits (time in ns, charge in ADU) on the same pixels
BG_DIGITS = {
    # within the resolution of the signal digit: merged, the charge saturates the ADC
    'pileup': [(0.8, 120)],
    # earlier than the signal digits by more than the resolution: a separate digit
    'separate': [(-8.0, 20)],
}


def first_ftl_sensor():
    """Return the ID of the first FTL sensor in the geometry."""
    geo = Belle2.VXD.GeoCache.getInstance()
    for layer in geo.getLayers(Belle2.VXD.SensorInfoBase.FTL):
        for ladder in geo.getLadders(layer):
            for sensor in geo.getSensors(ladder):
                return sensor
    raise RuntimeError('No FTL sensor in the geometry')


def digits_per_pixel(digits, sensor_id):
    """Return the digits of the sensor as {(u, v): [(time, charge), ...]} in store order."""
    result = {}
    for digit in digits:
        if digit.getSensorID() != sensor_id:
            continue
        result.setdefault((digit.getUCellID(), digit.getVCellID()), []).append((digit.getTime(), digit.getCharge()))
    return result


def check_times(name, found, expected):
    """Check the number of digits on a pixel and their times."""
    times = [time for time, charge in found]
    assert len(times) == len(expected), f'{name}: expected digits at {expected} ns, found {times}'
    for time, expected_time in zip(times, expected):
        assert abs(time - expected_time) < TIME_TOLERANCE, f'{name}: expected digits at {expected} ns, found {times}'


class MakeDeposits(basf2.Module):
    """Create FTLSimHits and BG overlay digits with known times on known pixels."""

    def initialize(self):
        """Register the inputs of the FTLDigitizer and of the BG overlay."""
        #: MCParticles, empty but needed by the FTLDigitizer
        self.mcparticles = Belle2.PyStoreArray(Belle2.MCParticle.Class(), 'MCParticles')
        self.mcparticles.registerInDataStore()
        #: FTLTrueHits, empty but needed by the FTLDigitizer
        self.truehits = Belle2.PyStoreArray(Belle2.FTLTrueHit.Class(), 'FTLTrueHits')
        self.truehits.registerInDataStore()
        #: FTLSimHits created by this module
        self.simhits = Belle2.PyStoreArray(Belle2.FTLSimHit.Class(), 'FTLSimHits')
        self.simhits.registerInDataStore()
        self.mcparticles.registerRelationTo(self.simhits)
        self.truehits.registerRelationTo(self.simhits)
        #: BG digits as provided by the BGOverlayInput
        self.bg_digits = Belle2.PyStoreArray(Belle2.FTLDigit.Class(), 'FTLDigits_beamBG')
        self.bg_digits.registerInDataStore()
        #: background info as set by the BGOverlayInput, required by the BGOverlayExecutor
        self.bkg_info = Belle2.PyStoreObj(Belle2.BackgroundInfo.Class(), 'BackgroundInfo', Belle2.DataStore.c_Persistent)
        self.bkg_info.registerInDataStore()
        self.bkg_info.create()
        self.bkg_info.obj().setMethod(Belle2.BackgroundInfo.c_Overlay)
        self.bkg_info.obj().setExtensionName('_beamBG')

    def event(self):
        """Create the SimHits and BG digits."""
        sensor_id = first_ftl_sensor()
        info = Belle2.VXD.GeoCache.getInstance().getSensorInfo(sensor_id)
        half_thickness = 0.5 * info.getThickness()
        for name, ((iu, iv), deposits) in DEPOSITS.items():
            u = info.getUCellPosition(iu, iv)
            v = info.getVCellPosition(iv)
            for time, electrons in deposits:
                # straight track through the sensor in the centre of the pixel
                simhit = Belle2.FTLSimHit(sensor_id, 211, time,
                                          array('f', [u, v, -half_thickness]), array('f', [u, v, half_thickness]))
                profile = std.vector('unsigned int')()
                profile.push_back(Belle2.VXDElectronDeposit(1.0, electrons).getPacked())
                simhit.setEnergyDeposit(profile)
                # background SimHits have no MCParticle
                simhit.setBackgroundTag(Belle2.BackgroundMetaData.bg_other)
                self.simhits.appendNew().__assign__(simhit)
        for name, bg_digits in BG_DIGITS.items():
            iu, iv = DEPOSITS[name][0]
            for time, charge in bg_digits:
                self.bg_digits.appendNew().__assign__(Belle2.FTLDigit(sensor_id, iu, iv, charge, time))


class CheckDigitizer(basf2.Module):
    """Check the FTLDigits of the FTLDigitizer, before the BG overlay."""

    def event(self):
        """Check the pile-up of the SimHits."""
        sensor_id = first_ftl_sensor()
        found = digits_per_pixel(Belle2.PyStoreArray('FTLDigits'), sensor_id)
        pixel = {name: found.get(DEPOSITS[name][0], []) for name in DEPOSITS}

        check_times('digitizer pileup', pixel['pileup'], [0.0])
        check_times('digitizer separate', pixel['separate'], [0.0, 10.0])
        check_times('digitizer leading_edge', pixel['leading_edge'], [0.0])
        # the piled-up digit has the charge of both deposits, about twice the one of a single deposit
        single = pixel['separate'][0][1]
        assert pixel['pileup'][0][1] > 1.6 * single, \
            f'piled-up charge {pixel["pileup"][0][1]} is not the sum of two deposits of {single} ADU'


class CheckSorted(basf2.Module):
    """Check the FTLDigits after the BG overlay and the FTLDigitSorter."""

    def event(self):
        """Check the pile-up of the BG digits and the ordering."""
        sensor_id = first_ftl_sensor()
        digits = Belle2.PyStoreArray('FTLDigits')
        found = digits_per_pixel(digits, sensor_id)
        pixel = {name: found.get(DEPOSITS[name][0], []) for name in DEPOSITS}

        check_times('overlay pileup', pixel['pileup'], [0.0])
        assert pixel['pileup'][0][1] == MAX_ADU_CODE, \
            f'piled-up BG digit: charge {pixel["pileup"][0][1]}, expected the ADC saturation {MAX_ADU_CODE}'
        check_times('overlay separate', pixel['separate'], [-8.0, 0.0, 10.0])
        assert pixel['separate'][0][1] == 20, f'separate BG digit: charge {pixel["separate"][0][1]}, expected 20'
        check_times('overlay leading_edge', pixel['leading_edge'], [0.0])

        # digits are sorted by sensor, row, column and time
        keys = [(d.getSensorID().getID(), d.getVCellID(), d.getUCellID(), d.getTime()) for d in digits]
        assert keys == sorted(keys), f'FTLDigits are not sorted: {keys}'


def main():
    """Main function to be executed if this script is run to avoid running if it's just imported."""
    basf2.set_random_seed(12345)

    path = basf2.create_path()
    path.add_module('EventInfoSetter', evtNumList=[5], expList=[0], runList=[0])
    # Analog readout with a fixed ADC range, independent of the defaults in the xml files
    path.add_module('Gearbox', overrideMultiple=[
        ("/DetectorComponent[@name='FTL']//ApplyBinaryReadout", 'false', ''),
        ("/DetectorComponent[@name='FTL']//MaxADUCode", str(MAX_ADU_CODE), ''),
    ])
    path.add_module('Geometry', useDB=False,
                    excludedComponents=['PXD', 'SVD', 'CDC', 'ECL', 'ARICH', 'TOP', 'KLM'],
                    additionalComponents=['FTL'])
    path.add_module(MakeDeposits())
    path.add_module('FTLDigitizer', DoubleHitResolution=DOUBLE_HIT_RESOLUTION)
    path.add_module(CheckDigitizer())
    path.add_module('BGOverlayExecutor', components=['FTL'])
    path.add_module('FTLDigitSorter', doubleHitResolution=DOUBLE_HIT_RESOLUTION)
    path.add_module(CheckSorted())

    basf2.process(path)


if __name__ == '__main__':
    main()
