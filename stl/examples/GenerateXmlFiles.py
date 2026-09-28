#!/usr/bin/env python3
# -*- coding: utf-8 -*-

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

# STL: 2 double layers, all u

# Run from stl/examples: python3 GenerateXmlFiles.py

# output:

# xmldir = "../xml/"     # safe for inspection
xmldir = "../data/"     # overwrite active!

fileNameS = "STL.xml"
fileNameC = "STL-Components.xml"

f = open(xmldir + fileNameC, 'w')

# Sensor parameters:

sensorL = {}
activeL = {}

sensorL["Shrt"] = 74.0  # Lennart Apr 2026
activeL["Shrt"] = 72.0  # minus guard

sensorL["Long"] = 104.0
activeL["Long"] = 102.0

sensorW = 52.0   # [mm] Lennart Apr 2026
activeW = 46.0   # [mm] minus 2x1 mm guard and 4 mm readout

sensorH = 0.640  # [mm] thickness for 0.6% X0 per half double layer
activeH = 0.200  # [mm] full depletion

offsetx = 5.0    # [mm] 1 mm guard + 4 mm readout from left edge
offsetz = 1.0    # [mm] guard from lower edge

pitch = 0.050    # [mm]
length = 2.000   # [mm]

Material = "Si"
Vdepletion = -120
BackVoltage = -160

BorderU = 6.0       # [mu]
BorderV = 4.0

ChargeThreshold = 2000     # [e] Landau in 200 mu Si starts at 12 ke
NoiseFraction = 0.00000000  # add noisy pixels
ApplyElectronicEffects = 'true'
ElectronicNoise = 200      # [e] wait for test beam with 2.5 mm strips
ApplyBinaryReadout = 'false'
BinaryHitThreshold = 200
ElectronToADU = 10          # [deka]  charge as unsigned short = 16 bits = 65535
MaxADUCode = 65535          # 16 bit unsigned shortxo
ApplyPoissonSmearing = 'true'
ApplyIntegrationWindow = 'true'
SegmentLength = 0.005            # [mm]  MiP in Si: 80 e / um
ElectronGroupSize = 400           # for drift
ElectronStepTime = 1.0
ElectronMaxSteps = 200

HardwareDelay = 0.0
ADCunit = 120          # not used for now: stay with [e]
CloudSize = 35   # [cm^2/s] electron diffusion in Si at 300 K = mob * kT/e
Gq = 1.0
X0average = 0.001

TanLorentzAngle = 0.12   # from Paul Schuetze for e in 1.5 T: 7 deg

ResolutionCoefficientU = 0.6
ResolutionCoefficientV = 0.6
IntegrationStart = -50
IntegrationEnd = 50

UV_layer = {6: 'U', 7: 'U', 8: 'U', 9: 'U'}

f.write('<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n')
f.write('<Components>\n')
f.write('   <!-- Geometry : 2 double layer u-v STL \n')
f.write('      -->\n')

# Python range to end-1:
for layer in range(6, 10):

    if layer == 6:  # 38 ladders
        radius = 264 - 8  # allow for double layer spacing
    if layer == 7:  # 38 ladders
        radius = 264 + 8  # allow for double layer spacing
    if layer < 8:  # 38 ladders
        # sensor center:
        posz_min = -479 + 37  # -476 = R*tan(-61 deg) to R*tan(69) = 688 = 1164 mm length
        types = ["Shrt", "Shrt", "Shrt", "Long", "Long", "Long", "Long", "Long", "Long", "Long", "Long", "Long"]
        # 3*75 + 9*105 = length 1170
        nsensor = len(types)  # 12
        zgap = 1.0   # [mm]
        shiftR = 0.0  # [mm] double-layer spacing
        ushift = 9.0  # [mm] overlap check OK
        rot = 0  # no stereo

    if layer == 8:  # 42 ladders
        radius = 292 - 8
    if layer == 9:  # 42 ladders
        radius = 292 + 8
    if layer > 7:  # 42 ladders
        # sensor center:
        posz_min = -530 + 37  # -506 = R*tan(-60deg) to R*tan(68deg) = 723 = 1229 mm
        types = ["Shrt", "Shrt", "Shrt", "Long", "Long", "Long", "Long", "Long", "Long", "Long", "Long", "Long", "Long"]
        # 3*75 + 10*105 = length 1275
        nsensor = len(types)  # 13
        zgap = 1.0   # [mm]
        shiftR = 0.0  # [mm] double-layer spacing
        ushift = 9.5  # [mm]
        rot = 0

    f.write('  <Ladder layer=\"' + str(layer) + '\">\n')

    if (layer == 6):  # info
        f.write('    <!-- shift defines the shift of the sensor center along the rphi direction\n')
        f.write('         of the ladder to create the windmill structure -->\n')

    f.write('    <shift  unit=\"mm\">' + str(ushift) + '</shift>\n')

    if (layer == 6):
        f.write('    <!-- radius (together with the phi angle specified in STL.xml for each\n')
        f.write('         ladder) specifies the center of the local coordinate system for the\n')
        f.write('         ladder: x along rphi, 0 at specified phi, y going outward 0 at\n')
        f.write('         specified radius, z = global z, 0 at global 0 -->\n')

    f.write('    <radius unit=\"mm\">' + str(radius) + '</radius>\n')

    posZ = posz_min

    for i in range(0, nsensor):

        cmd1 = '    <Sensor id=\"' + str(i+1) + '\"' + ' type=\"' + types[i] + UV_layer[layer] + \
            '\" unit=\"mm\" flipV=\"true\">' + '<z unit=\"mm\">' + str(posZ) + \
            '</z><shift unit=\"mm\">0.0</shift><shiftR unit=\"mm\">' + str(0.0) + \
            '</shiftR><rotation unit=\"deg\">' + str(rot) + '</rotation></Sensor>\n'
        # flipV used in vxd/geometry as getFlipV()
        f.write(cmd1)

        if i+1 < nsensor:
            posZ += zgap + sensorL[types[i]]/2 + sensorL[types[i+1]]/2

    f.write('  </Ladder>\n')

    f.write('\n')

# define sensor types: (V is not used)

type = ("Shrt", "Long")  # tuple, fixed
uv = ("U", "V")  # fixed tuple

for i in range(0, 2):  # Long Short

    for j in range(0, 2):  # U V

        f.write('<Sensor type=\"' + type[i] + uv[j] + '\">\n')
        f.write('  <Color>#006699</Color>\n')
        f.write('  <Material>' + Material + '</Material>\n')
        f.write('  <width unit=\"mm\">' + str(sensorW) + '</width>\n')
        f.write('  <length unit=\"mm\">' + str(sensorL[type[i]]) + '</length>\n')
        f.write('  <height unit=\"mm\">' + str(sensorH) + '</height>\n')
        f.write('  <!-- active area relative to the lower left edge of the module\n')
        f.write('       (the point with the most negative local coordinates) -->\n')
        f.write('  <Active>\n')
        f.write('    <Color>#f00</Color>\n')
        f.write('    <u unit=\"mm\">' + str(offsetx) + '</u>\n')
        f.write('    <v unit=\"mm\">' + str(offsetz) + '</v>\n')
        f.write('    <w>top</w>\n')
        f.write('    <width unit=\"mm\">' + str(activeW) + '</width>\n')
        f.write('    <length unit=\"mm\">' + str(activeL[type[i]]) + '</length>\n')
        f.write('    <height unit=\"mm\">' + str(activeH)+'</height>\n')
        f.write('    <!-- limit the Geant4 stepsize to get precise information on the Landau fluctuation -->\n')
        f.write('    <stepSize unit=\"um\">5</stepSize>\n')
        if j == 0:
            npixU = int(activeW / pitch)
            npixV = int(activeL[type[i]] / length)
        else:
            npixU = int(activeW / length)
            npixV = int(activeL[type[i]] / pitch)
        f.write('    <pixelsU>' + str(npixU) + '</pixelsU>\n')
        f.write('    <pixelsV>' + str(npixV) + '</pixelsV>\n')

        f.write('    <!-- physical attributes for digitization -->\n')
        f.write('      <Vdepletion unit=\"V\">' + str(Vdepletion) + '</Vdepletion>\n')
        f.write('      <BackVoltage unit=\"V\">' + str(BackVoltage) + '</BackVoltage>\n')
        f.write('      <BorderU unit=\"um\">' + str(BorderU) + '</BorderU>\n')
        f.write('      <BorderV unit=\"um\">' + str(BorderV) + '</BorderV>\n')
        f.write('      <ChargeThreshold unit=\"ADU\">' + str(ChargeThreshold) + '</ChargeThreshold>\n')
        f.write('      <NoiseFraction>' + str(NoiseFraction) + '</NoiseFraction>\n')
        f.write('      <!-- Parameters that were in the digitizer -->\n')
        f.write('      <!-- Apply electronic effects? -->\n')
        f.write('      <ApplyElectronicEffects>' + ApplyElectronicEffects + '</ApplyElectronicEffects>\n')
        f.write('      <!-- Noise added by the electronics, set in ENC -->\n')
        f.write('      <ElectronicNoise unit=\"ENC\">' + str(ElectronicNoise) + '</ElectronicNoise>\n')
        f.write('      <!-- Apply binary readout? -->\n')
        f.write('      <ApplyBinaryReadout>' + ApplyBinaryReadout + '</ApplyBinaryReadout>\n')
        f.write('      <!-- Binary hit treshold, set in ENC -->\n')
        f.write('      <BinaryHitThreshold unit=\"ENC\">' + str(BinaryHitThreshold) + '</BinaryHitThreshold>\n')
        f.write('      <!-- ENC equivalent of 1 ADU -->\n')
        f.write('      <ElectronToADU unit=\"ENC\">' + str(ElectronToADU) + '</ElectronToADU>\n')
        f.write('      <!-- Maximum code for analog to digital converter (clamping) -->\n')
        f.write('      <MaxADUCode>' + str(MaxADUCode) + '</MaxADUCode>\n')
        f.write('      <!-- Apply Poisson smearing of electrons collected on pixels -->\n')
        f.write('      <ApplyPoissonSmearing>' + str(ApplyPoissonSmearing) + '</ApplyPoissonSmearing>\n')
        f.write('      <!-- Use integration window? -->\n')
        f.write('      <ApplyIntegrationWindow>' + str(ApplyIntegrationWindow) + '</ApplyIntegrationWindow>\n')
        f.write('      <!-- Maximum segment length (in mm) -->\n')
        f.write('      <SegmentLength unit=\"mm\">' + str(SegmentLength) + '</SegmentLength>\n')
        f.write('      <!-- Split Signalpoints in smaller groups of N electrons (in e) -->\n')
        f.write('      <ElectronGroupSize>' + str(ElectronGroupSize) + '</ElectronGroupSize>\n')
        f.write('      <!-- Time step for tracking electron groups in readout plane (in ns) -->\n')
        f.write('      <ElectronStepTime unit=\"ns\">' + str(ElectronStepTime) + '</ElectronStepTime>\n')
        f.write('      <!-- Maximum number of steps when propagating electrons -->\n')
        f.write('      <ElectronMaxSteps>' + str(ElectronMaxSteps) + '</ElectronMaxSteps>\n')
        f.write('      <!-- Constant time delay between bunch crossing and switching on triggergate (in ns) -->\n')
        f.write('      <HardwareDelay unit=\"ns\">' + str(HardwareDelay) + '</HardwareDelay>\n')
        f.write('      <!-- ADC conversion factor -->\n')
        f.write('      <ADCunit>' + str(ADCunit) + '</ADCunit>\n')
        f.write('      <!-- Diffusion coefficient [cm^2/s] -->\n')
        f.write('      <CloudSize>' + str(CloudSize) + '</CloudSize>\n')
        f.write('      <!-- ADC gain factor -->\n')
        f.write('      <Gq>' + str(Gq) + '</Gq>\n')
        f.write('      <!-- Averaged sensors X0 (for perpendicular incidence) -->\n')
        f.write('      <X0average>' + str(X0average) + '</X0average>\n')
        f.write('      <!-- Tangent of Lorentz angle -->\n')
        f.write('      <TanLorentzAngle>' + str(TanLorentzAngle) + '</TanLorentzAngle>\n')
        f.write('      <!-- Spatial resolution coefficient for u axis -->\n')
        f.write('      <ResolutionCoefficientU>' + str(ResolutionCoefficientU) + '</ResolutionCoefficientU>\n')
        f.write('      <!-- Spatial resolution coefficient for v axis -->\n')
        f.write('      <ResolutionCoefficientV>' + str(ResolutionCoefficientV) + '</ResolutionCoefficientV>\n')
        f.write('      <!-- Integration time for Generic Pixel -->\n')
        f.write('      <IntegrationStart unit=\"ns\">' + str(IntegrationStart) + '</IntegrationStart>\n')
        f.write('      <IntegrationEnd   unit=\"ns\">' + str(IntegrationEnd) + '</IntegrationEnd>\n')
        f.write('    </Active>\n')
        f.write('  </Sensor>\n')

f.write('\n')
f.write('</Components>\n')
f.close()

# STL half-shells:

f = open(xmldir + fileNameS, 'w')

DefaultMaterial = 'Air'
OnlyActiveMaterial = 'false'
ActiveStepSize = 5
OnlyPrimaryTrueHits = 'false'
ActiveChips = 'false'
SeeNeutrons = 'false'
SensitiveThreshold = 1.0
AlignmentFile = 'STL-Alignment.xml'
EnvelopeFile = 'STL-Envelope.xml'
SupportFile = 'STL-Support.xml'
ComponentsFile = fileNameC
RadiationSensorsFile = 'STL-RadiationSensors.xml'
shellAngleYing = 0
shellAngleYang = 180
nLadders_on_layer = {6: 38, 7: 38, 8: 42, 9: 42}   # should be even number of ladders
shiftPhi_on_layer = {6: 0, 7: 0, 8: 0, 9: 0}


f.write('<?xml version=\"1.0\" encoding="UTF-8\"?>\n')
f.write('<DetectorComponent name="STL\" xmlns:xi="http://www.w3.org/2001/XInclude\">\n')
f.write('  <Creator library=\"stl\">STLCreator</Creator>\n')
f.write('  <Content>\n')
f.write('    <!-- Set the default Material for the Envelope and Components which do not have a Material assigned -->\n')
f.write('    <DefaultMaterial>' + DefaultMaterial + '</DefaultMaterial>\n')
f.write('    <!--If this is true, all dead Material will be ignored and only the active\n')
f.write('        Material will be placed and the rest of the Detector will be filled\n')
f.write('        with DefaultMaterial -->\n')
f.write('    <OnlyActiveMaterial>' + OnlyActiveMaterial + '</OnlyActiveMaterial>\n')
f.write('    <!-- Set the  stepsize to be used in senistive volumes -->\n')
f.write('    <ActiveStepSize unit=\"um\">' + str(ActiveStepSize) + '</ActiveStepSize>\n')
f.write('    <!-- If this is true, TrueHits will only be created for primary particles,\n')
f.write('         secondaries produced by Geant4 will not create TrueHits -->\n')
f.write('    <OnlyPrimaryTrueHits>' + OnlyPrimaryTrueHits + '</OnlyPrimaryTrueHits>\n')
f.write('    <!--Settings for background and exposure studies -->\n')
f.write('    <ActiveChips desc=\"Set to true to make chips on sensors sensitive\">' + ActiveChips + '</ActiveChips>\n')
f.write('    <SeeNeutrons desc=\"Set to true to make sensitive detectors see neutrons\">' + SeeNeutrons + '</SeeNeutrons>\n')
f.write('    <SensitiveThreshold desc=\"Minimum deposited energy per geant4 step\" unit=\"eV\">' +
        str(SensitiveThreshold) + '</SensitiveThreshold>\n')
f.write('    <!-- Include Alignment information -->\n')
f.write('    <xi:include href=\"' + AlignmentFile + '\"/>\n')
f.write('    <!-- Include definition of logical volume encapsulating the STL -->\n')
f.write('    <!--xi:include href=\"' + EnvelopeFile + '\"/-->\n')
f.write('    <!-- Include the definition of the mechanical support -->\n')
f.write('    <!--xi:include href=\"' + SupportFile + '\"/-->\n')
f.write('    <!-- Include the definition of all the components like ladders, sensors and\n')
f.write('         chips -->\n')
f.write('    <xi:include href=\"' + ComponentsFile + '\"/>\n')
f.write('    <!-- include radiation sensor definition -->\n')
f.write('    <!--xi:include href=\"' + RadiationSensorsFile + '\"/-->\n')
f.write('\n')
f.write('    <!-- STL is build as two half shells which will be attached to the beampipe\n')
f.write('         from the sides. We follow this scheme in the simulation geometry for\n')
f.write('         alignment purposes. Each shell consists of a number of ladders for\n')
f.write('         each layer. -->\n')
f.write('    <HalfShell name=\"Ying\">\n')
f.write('      <!-- For this shell we place the support without any rotation -->\n')
f.write('      <shellAngle unit=\"deg\">' + str(shellAngleYing) + '</shellAngle>\n')
f.write('      <!-- Define the ladders in each layer with increasing phi angle -->\n')

# half-shell Ying
for layer in range(6, 10):

    nLadders = nLadders_on_layer[layer]
    nLaddersYing = int(nLadders/2)
    shiftPhi = shiftPhi_on_layer[layer]

    f.write('      <Layer id=\"' + str(layer) + '\">\n')
    dPhi = 360/nLadders

    for id in range(1, nLaddersYing+1):

        ang = str(dPhi*(id-1) + shiftPhi)

        angt = ang[0:6]  # digits?

        cmd = '        <Ladder id=\"' + str(id) + '\"' + '><phi unit=\"deg\">' + angt + '</phi></Ladder>\n'

        f.write(cmd)

    f.write('      </Layer>\n')
f.write('    </HalfShell>\n')

# Yang
f.write('    <HalfShell name="Yang">\n')
f.write('      <!-- Place the support with an rotation of 180 degree around the z-axis\n')
f.write('           compared to form second half -->\n')
f.write('      <shellAngle unit=\"deg\">' + str(shellAngleYang) + '</shellAngle>\n')
f.write('      <!-- Define the ladders in each layer with increasing phi angle. The\n')
f.write('           ladder ids are unique per layer and thus are continued from the\n')
f.write('           first half shell -->\n')

for layer in range(6, 10):

    nLadders = nLadders_on_layer[layer]
    nLaddersYing = int(nLadders/2)
    shiftPhi = shiftPhi_on_layer[layer]

    f.write('      <Layer id=\"' + str(layer) + '\">\n')
    dPhi = 360/nLadders

    for id in range(nLaddersYing+1, nLadders+1):

        ang = str(dPhi*(id-1) + shiftPhi)

        angt = ang[0:6]  # digits?

        cmd = '        <Ladder id=\"' + str(id) + '\"' + '><phi unit=\"deg\">' + angt + '</phi></Ladder>\n'

        f.write(cmd)
    f.write('      </Layer>\n')

f.write('    </HalfShell>\n')
f.write('  </Content>\n')
f.write('</DetectorComponent>\n')
f.close()
