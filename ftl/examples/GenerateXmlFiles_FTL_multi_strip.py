#!/usr/bin/env python3
# -*- coding: utf-8 -*-

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

# create 1 layer FTL
import json
import math
import sys

# read the configrations from the json file
with open("FTL_config.json", "r") as f:
    conf_all = json.load(f)

R_ = sys.argv[1] if len(sys.argv) > 1 else '17cm'
print('Generating xml for FTL at r = ', R_)
conf_ = conf_all[R_]
pitchSize_s = ['largeP', 'smallP', 'strip'][-1]

# setup the output files
fileName = f"FTL-{R_}.xml"
fileNameC = f"FTL-{R_}-Components.xml"

f = open('../data/' + fileNameC, 'w')

# Mechanical margins around the active area in r-phi [mm]
# There is no margin along z: the sensors do not overlap there, and the sensor length
# in the config already divides the ladder length given by the acceptance angles
MECH_MARGIN_W = 4.0
ACTIVE_MARGIN_W = 3.0

# Passive r-phi border on EACH side of the active area, as a fraction of activeW.
# Example: 0.27 → passive strip width = 27% of active width per side (54% total).
# Physical module width: sensorW = activeW * (1 + 2 * PASSIVE_FRAC_U_PER_SIDE)
PASSIVE_FRAC_U_PER_SIDE = 0.27
# If True, reduce ladder shift when module overlap exceeds total passive width
PASSIVE_OVERLAP_ONLY = True

# configurations
Material = "Si"
X0Si = 0.0937
X = 0.00439
Xi = 0.001  # 0.002

# Active (sensitive) size from config — digitization pixels cover this region only
activeW = conf_['sensor_width_mm'] + ACTIVE_MARGIN_W
activeL = conf_['sensor_length_mm']

# Physical module: extra passive width in r-phi for windmill overlap (z length unchanged)
passive_margin_u = PASSIVE_FRAC_U_PER_SIDE * activeW
sensorW = activeW + 2.0 * passive_margin_u
sensorL = conf_['sensor_length_mm']
# sensorH = 0.700  # str(X0Si*X*1e3)  0.75%X0
# sensorH = 3.3   # str(X0Si*X*1e3)   3.5%X0
sensorH = 1.14   # str(X0Si*X*1e3)   1.2%X0
sensorHi = 0.095  # str(X0Si*Xi*1e3)

# activeH = 0.030
activeH = 0.03
# Center active in module: offsetU places <Active> inside wider passive <Sensor>
offsetU = passive_margin_u
offsetV = 0.0

passive_total_u = sensorW - activeW
passive_frac_total_u = passive_total_u / activeW  # total passive u / active u

# Digitization: pixelsU/pixelsV are defined inside <Active> only (not on passive borders).
# They come from FTL_config.json pitch × active sensor size.
if pitchSize_s == 'largeP':
    pixelsU = 55
    pixelsV = 91
if pitchSize_s == 'strip':
    pixelsU = int(conf_['pixelU'])
    pixelsV = int(conf_['pixelV'])
if pitchSize_s == 'smallP':
    # STL_reso
    # pitch size = 0.0755mm
    pixelsU = 295
    pixelsV = 484

BulkDoping = 10.0
BackVoltage = -30
TopVoltage = -5.0
BorderU = 6.0
BorderV = 4.0
ChargeThreshold = 1.25
NoiseFraction = 0.00000000
ApplyElectronicEffects = 'true'
ElectronicNoise = 20.0
ApplyBinaryReadout = 'false'
BinaryHitThreshold = 200
ElectronToADU = 120
MaxADUCode = 127
ApplyPoissonSmearing = 'true'
ApplyIntegrationWindow = 'true'
SegmentLength = 0.005
ElectronGroupSize = 100
ElectronStepTime = 1.0
ElectronMaxSteps = 200
HardwareDelay = 0.0
ADCunit = 120
CloudSize = 0.000085
Gq = 1.0
X0average = 0.001
TanLorentzAngle = 0.24
ResolutionCoefficientU = 0.6
ResolutionCoefficientV = 0.6
IntegrationStart = 0
IntegrationEnd = 50
unitThinU = 2.0
unitThinV = 0.0
timingRes = 0.050  # ns


nlayer = 1  # FTL: 15
nsensor = 0
type = ""
start = 0
gap = 0
shiftL = 0
radius = 0

f.write('<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n')
f.write('<Components>\n')
f.write('   <!-- FTL layout: VTX-style ladder shift windmill.\n')
f.write(f'        passive u per side = {PASSIVE_FRAC_U_PER_SIDE:.3f} x activeW\n')
f.write(f'        passive u total      = {passive_frac_total_u:.3f} x activeW\n')
f.write('        pixelsU/pixelsV apply to <Active> only, not passive module border.\n')
f.write('      -->\n')

for layer in [15]:

    type = 'layerftl'
    nsensor = conf_['n_sensors_z']
    # z_min_mm is the edge of the ladder, the sensor positions are the sensor centers
    start = conf_['z_min_mm'] + sensorL/2.
    gap = conf_['gap_z_mm']
    n_phi = conf_['n_ladders_phi']
    R = conf_['radius_mm']
    # VTX-style windmill: tangential ladder shift (no sensor rotation).
    # Larger shift → more tangential stagger (stronger windmill).
    # Half the chord between adjacent ladder phi positions at this radius.
    chord = 2.0 * R * math.sin(math.pi / n_phi)
    shiftL = 2.1*R * math.sin(math.pi / n_phi)
    overlap_approx = sensorW - chord
    if PASSIVE_OVERLAP_ONLY and overlap_approx > passive_total_u and overlap_approx > 0:
        shiftL *= passive_total_u / overlap_approx
    shiftL = round(shiftL, 4)
    radius = conf_['radius_mm'] + sensorH/2.

    print(f'  activeW (sensitive)      = {activeW:.3f} mm')
    print(f'  sensorW (physical r-phi) = {sensorW:.3f} mm')
    print(f'  passive u per side       = {passive_margin_u:.3f} mm  ({PASSIVE_FRAC_U_PER_SIDE:.3f} x activeW)')
    print(f'  passive u total          = {passive_total_u:.3f} mm  ({passive_frac_total_u:.3f} x activeW)')
    print(f'  pixelsU x pixelsV        = {pixelsU} x {pixelsV}  (active area only)')
    print(f'  ladder shift             = {shiftL:.3f} mm')
    print(f'  phi chord                = {chord:.3f} mm')
    print(f'  approx tangential overlap= {overlap_approx:.3f} mm')

    f.write('  <Ladder layer=\"' + str(layer) + '\">\n')
    f.write('    <!-- shift defines the shift of the sensor center along the rphi direction\n')
    f.write('         of the ladder to create the windmill structure -->\n')
    f.write('    <shift  unit=\"mm\">' + str(shiftL) + '</shift>\n')
    f.write('    <!-- radius (together with the phi angle specified in FTL.xml for each\n')
    f.write('         ladder) specifies the center of the local coordinate system for the\n')
    f.write('         ladder: x along rphi, 0 at specified phi, y going outward 0 at\n')
    f.write('         specified radius, z = global z, 0 at global 0 -->\n')
    f.write('\n')
    f.write('    <!-- The nominal radius of the inner layer is 14 mm, but this is the inner\n')
    f.write('         surface of the sensor and here we give the center of the sensor, so\n')
    f.write('         let\'s add half of the thickness of supporting balcony (0.2mm) -->\n')
    f.write('    <radius unit=\"mm\">' + str(radius) + '</radius>\n')

    f.write('    <!-- The value of Sensors is the global z position -->\n')

    for id in range(0, nsensor):
        pos = start + (sensorL+gap)*id
        posZ = str(pos)

        cmd1 = '    <Sensor id=\"' + str(id+1) + '\"' + ' type=\"' + type + \
            '\" unit=\"mm\" flipV=\"true\">' + posZ[0:8] + '</Sensor>\n'

        f.write(cmd1)

    f.write('  </Ladder>\n')

    f.write('\n')

type = ["layerftl"]
length = [sensorL]
width = [sensorW]
height = [sensorH]
lengthA = [activeL]
widthA = [activeW]
heightA = [activeH]
pixels = [pixelsV]
timing_reso = [timingRes]
ApplyBinaryReadouts = [ApplyBinaryReadout]
BinaryHitThresholds = [100]

for i in range(0, 1):

    f.write('<Sensor type=\"' + type[i] + '\">\n')
    f.write('  <Material>' + Material + '</Material>\n')
    f.write('  <width unit=\"mm\">' + str(width[i]) + '</width>\n')
    f.write('  <length unit=\"mm\">' + str(length[i]) + '</length>\n')
    f.write('  <height unit=\"mm\">' + str(height[i]) + '</height>\n')
    f.write('  <!-- definition of the active area of the module which is a part of the\n')
    f.write('       whole thing. The position is given relative to the lower left edge of\n')
    f.write('       the module (the point with the most negative local coordinates). -->\n')
    f.write('  <Active>\n')
    f.write(f'    <!-- Active/sensitive region: {pixelsU} x {pixelsV} pixels; passive border is outside -->\n')
    f.write('    <u unit=\"mm\">' + str(offsetU) + '</u>\n')
    f.write('    <v unit=\"mm\">' + str(offsetV) + '</v>\n')
    f.write('    <w>top</w>\n')
    f.write('    <width unit=\"mm\">' + str(widthA[i]) + '</width>\n')
    f.write('    <length unit=\"mm\">' + str(lengthA[i]) + '</length>\n')
    f.write('    <height unit=\"mm\">' + str(heightA[i])+'</height>\n')
    f.write('    <!-- define the number of pixels in rphi direction -->\n')
    f.write('    <pixelsU>' + str(pixelsU) + '</pixelsU>\n')
    f.write('    <pixelsV>' + str(pixels[i]) + '</pixelsV>\n')
    f.write('     <!--\n')
    f.write('           Maybe all those parameters don\'t make sense for Generic Pixel\n')
    f.write('\n')
    f.write('           Parameters describing the physical attributes of the sensor needed\n')
    f.write('           for digitization. The voltages might be time dependent and than\n')
    f.write('           should be placed somewhere else -->\n')
    f.write('      <BulkDoping unit=\"1/um^3\">' + str(BulkDoping) + '</BulkDoping>\n')
    f.write('      <BackVoltage unit=\"V\">' + str(BackVoltage) + '</BackVoltage>\n')
    f.write('      <TopVoltage unit=\"V\">' + str(TopVoltage) + '</TopVoltage>\n')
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
    f.write('      <ApplyBinaryReadout>' + str(ApplyBinaryReadouts[i]) + '</ApplyBinaryReadout>\n')
    f.write('      <!-- Binary hit treshold, set in ENC -->\n')
    f.write('      <BinaryHitThreshold unit=\"ENC\">' + str(BinaryHitThresholds[i]) + '</BinaryHitThreshold>\n')
    f.write('      <!-- ENC equivalent of 1 ADU -->\n')
    f.write('      <ElectronToADU unit=\"ENC\">' + str(ElectronToADU) + '</ElectronToADU>\n')
    f.write('      <!-- Maximum code for analog to digital converter (clamping) -->\n')
    f.write('      <MaxADUCode>' + str(MaxADUCode) + '</MaxADUCode>\n')
    f.write('      <!-- Apply Poisson smearing of electrons collected on pixels -->\n')
    f.write('      <ApplyPoissonSmearing>' + str(ApplyPoissonSmearing) + '</ApplyPoissonSmearing>\n')
    f.write('      <!-- Use integration window? -->\n')
    f.write('      <ApplyIntegrationWindow>' + str(ApplyIntegrationWindow) + '</ApplyIntegrationWindow>\n')
    f.write('      <!-- Maximum segment length (in mm) -->\n')
    f.write('      <SegmentLength unit=\"mm\">' + str(0.005) + '</SegmentLength>\n')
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
    f.write('      <!-- Diffusion coefficient TODO add unit? is it diffusion coeff or cloud size??-->\n')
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
    f.write('      <!-- Timing Resolution -->\n')
    f.write('      <TimingResolution unit=\"ns\">' + str(timing_reso[i]) + '</TimingResolution>\n')
    f.write('    </Active>\n')
    f.write('  </Sensor>\n')
    f.write('\n')

f.write('</Components>\n')

f = open('../data/' + fileName, 'w')

DefaultMaterial = 'Air'
OnlyActiveMaterial = 'false'
ActiveStepSize = 5
OnlyPrimaryTrueHits = 'false'
ActiveChips = 'false'
SeeNeutrons = 'false'
SensitiveThreshold = 0.1
AlignmentFile = 'FTL-Alignment.xml'
EnvelopeFile = 'FTL-Envelope.xml'
SupportFile = 'FTL-Support.xml'
ComponentsFile = fileNameC
RadiationSensorsFile = 'FTL-RadiationSensors.xml'
shellAngleYing = 0
shellAngleYang = 180

f.write('<?xml version=\"1.0\" encoding="UTF-8\"?>\n')
f.write('<DetectorComponent name="FTL\" xmlns:xi="http://www.w3.org/2001/XInclude\">\n')
f.write('  <Creator library=\"ftl\">FTLCreator</Creator>\n')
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
f.write('    <!-- Include definition of logical volume encapsulating the FTL -->\n')
f.write('    <!--xi:include href=\"' + EnvelopeFile + '\"/-->\n')
f.write('    <!-- Include the definition of the mechanical support -->\n')
f.write('    <!--xi:include href=\"' + SupportFile + '\"/-->\n')
f.write('    <!-- Include the definition of all the components like ladders, sensors and\n')
f.write('         chips -->\n')
f.write('    <xi:include href=\"' + ComponentsFile + '\"/>\n')
f.write('    <!-- include radiation sensor definition -->\n')
f.write('    <!--xi:include href=\"' + RadiationSensorsFile + '\"/-->\n')
f.write('\n')
f.write('    <!-- FTL is build as two half shells which will be attached to the beampipe\n')
f.write('         from the sides. We follow this scheme in the simulation geometry for\n')
f.write('         alignment purposes. Each shell consists of a number of ladders for\n')
f.write('         each layer. -->\n')
f.write('    <HalfShell name=\"Ying\">\n')
f.write('      <!-- For this shell we place the support without any rotation -->\n')
f.write('      <shellAngle unit=\"deg\">' + str(shellAngleYing) + '</shellAngle>\n')
f.write('      <!-- Define the ladders in each layer with increasing phi angle -->\n')

nlayers = 1
nLaddersYing = 0
nLaddersYang = 0
nLadders = 0
shiftPhi = 0

# Ying
for layer in [15]:

    nLaddersYing = int(conf_['n_ladders_phi']/2)
    nLadders = int(conf_['n_ladders_phi'])
    shiftPhi = 1.8

    f.write('      <Layer id=\"' + str(layer) + '\">\n')
    dPhi = 360/nLadders

    for id in range(1, nLaddersYing+1):

        ang = str(dPhi*(id-1) + shiftPhi)
        angt = ang[0:6]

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


for layer in [15]:

    nLaddersYing = int(conf_['n_ladders_phi']/2)
    nLadders = int(conf_['n_ladders_phi'])
    shiftPhi = 1.8

    f.write('      <Layer id=\"' + str(layer) + '\">\n')
    dPhi = 360/nLadders

    for id in range(nLaddersYing+1, nLadders+1):

        ang = str(dPhi*(id-1) + shiftPhi)
        angt = ang[0:6]

        cmd = '        <Ladder id=\"' + str(id) + '\"' + '><phi unit=\"deg\">' + angt + '</phi></Ladder>\n'
        f.write(cmd)
    f.write('      </Layer>\n')

f.write('    </HalfShell>\n')
f.write('  </Content>\n')
f.write('</DetectorComponent>\n')
f.close()
print('Done!!')
