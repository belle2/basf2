/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#include <ftl/geometry/GeoFTLCreator.h>
#include <vxd/geometry/GeoCache.h>
#include <ftl/geometry/SensorInfo.h>
#include <ftl/simulation/SensitiveDetector.h>

#include <simulation/background/BkgSensitiveDetector.h>

#include <geometry/Materials.h>
#include <geometry/CreatorFactory.h>
#include <geometry/utilities.h>
#include <framework/gearbox/GearDir.h>
#include <framework/gearbox/Unit.h>
#include <framework/logging/Logger.h>

#include <cmath>
#include <boost/format.hpp>

#include <G4LogicalVolume.hh>
#include <G4PVPlacement.hh>

//Shapes
#include <G4Box.hh>
#include <G4Tubs.hh>
#include <G4Polycone.hh>
#include <G4SubtractionSolid.hh>

using namespace std;
using namespace boost;

namespace Belle2 {
  using namespace geometry;
  /** Namespace to encapsulate code needed for simulation and reconstrucion of the FTL */
  namespace FTL {

    /** Register the creator */
    geometry::CreatorFactory<GeoFTLCreator> GeoFTLFactory("FTLCreator");

    GeoFTLCreator::~GeoFTLCreator()
    {
      for (SensorInfo* sensorInfo : m_SensorInfo) delete sensorInfo;
      m_SensorInfo.clear();
    }

    VXD::SensorInfoBase* GeoFTLCreator::createSensorInfo(const VXDGeoSensorPar& sensor)
    {

      const FTLSensorInfoPar& infoPar = dynamic_cast<const FTLSensorInfoPar&>(*sensor.getSensorInfo());

      SensorInfo* info = new SensorInfo(
        VxdID(0, 0, 0),
        infoPar.getWidth(),
        infoPar.getLength(),
        infoPar.getThickness(),
        infoPar.getUCells(),
        infoPar.getVCells1()
      );
      info->setFTLSensorParams(
        infoPar.getBulkDoping() / (Unit::um * Unit::um * Unit::um),
        infoPar.getBackVoltage(),
        infoPar.getTopVoltage(),
        infoPar.getBorderU(),
        infoPar.getBorderV(),
        infoPar.getChargeThreshold(),
        infoPar.getNoiseFraction(),
        infoPar.getApplyElectronicEffects(),
        infoPar.getElectronicNoise(),
        infoPar.getApplyBinaryReadout(),
        infoPar.getBinaryHitThreshold(),
        infoPar.getElectronToADU(),
        infoPar.getMaxADUCode(),
        infoPar.getApplyPoissonSmearing(),
        infoPar.getApplyIntegrationWindow(),
        infoPar.getSegmentLength(),
        infoPar.getElectronGroupSize(),
        infoPar.getElectronStepTime(),
        infoPar.getElectronMaxSteps(),
        infoPar.getHardwareDelay(),
        infoPar.getADCunit(),
        infoPar.getCloudSize(),
        infoPar.getGq(),
        infoPar.getX0average(),
        infoPar.getTanLorentzAngle(),
        infoPar.getResolutionCoefficientU(),
        infoPar.getResolutionCoefficientV(),
        infoPar.getTimmingResolution()
      );
      info->setIntegrationWindow(
        infoPar.getIntegrationStart(),
        infoPar.getIntegrationEnd()
      );

      m_SensorInfo.push_back(info);
      return info;
    }

    FTLSensorInfoPar* GeoFTLCreator::readSensorInfo(const GearDir& sensor)
    {
      FTLSensorInfoPar* info = new FTLSensorInfoPar(
        VxdID(0, 0, 0),
        sensor.getLength("width"),
        sensor.getLength("length"),
        sensor.getLength("height"),
        sensor.getInt("pixelsU"),
        sensor.getInt("pixelsV[1]")
      );

      info->setFTLSensorParams(
        sensor.getDouble("BulkDoping"),
        sensor.getWithUnit("BackVoltage"),
        sensor.getWithUnit("TopVoltage"),
        sensor.getLength("BorderU"),
        sensor.getLength("BorderV"),
        sensor.getDouble("ChargeThreshold"),
        sensor.getDouble("NoiseFraction"),
        sensor.getBool("ApplyElectronicEffects"),
        sensor.getDouble("ElectronicNoise"),
        sensor.getBool("ApplyBinaryReadout"),
        sensor.getDouble("BinaryHitThreshold"),
        sensor.getDouble("ElectronToADU"),
        sensor.getDouble("MaxADUCode"),
        sensor.getBool("ApplyPoissonSmearing"),
        sensor.getBool("ApplyIntegrationWindow"),
        sensor.getLength("SegmentLength"),
        sensor.getDouble("ElectronGroupSize"),
        sensor.getTime("ElectronStepTime"),
        sensor.getDouble("ElectronMaxSteps"),
        sensor.getTime("HardwareDelay"),
        sensor.getDouble("ADCunit"),
        sensor.getDouble("CloudSize"),
        sensor.getDouble("Gq"),
        sensor.getDouble("X0average"),
        sensor.getDouble("TanLorentzAngle"),
        sensor.getDouble("ResolutionCoefficientU"),
        sensor.getDouble("ResolutionCoefficientV"),
        sensor.getDouble("TimmingResolution")
      );
      info->setIntegrationWindow(
        sensor.getTime("IntegrationStart"),
        sensor.getTime("IntegrationEnd")
      );
      return info;
    }


    FTLGeometryPar GeoFTLCreator::createConfiguration(const GearDir& content)
    {
      // Create an empty payload
      FTLGeometryPar ftlGeometryPar;

      //Read prefix ('SVD' or 'PXD' or 'VTX' or 'FTL')
      ftlGeometryPar.setPrefix(m_prefix);

      //Read some global parameters
      VXDGlobalPar globals((float)content.getDouble("ElectronTolerance", 100),
                           (float)content.getDouble("MinimumElectrons", 10),
                           content.getLength("ActiveStepSize", 0.005),
                           content.getBool("ActiveChips", false),
                           content.getBool("SeeNeutrons", false),
                           content.getBool("OnlyPrimaryTrueHits", false),
                           content.getBool("OnlyActiveMaterial", false),
                           (float)content.getLength("DistanceTolerance", 0.005),
                           content.getString("DefaultMaterial", "Air")
                          );
      ftlGeometryPar.setGlobalParams(globals);

      //Read envelope parameters
      GearDir envelopeParams(content, "Envelope/");
      VXDEnvelopePar envelope(envelopeParams.getString("Name", ""),
                              envelopeParams.getString("Material", "Air"),
                              envelopeParams.getString("Color", ""),
                              envelopeParams.getAngle("minPhi", 0),
                              envelopeParams.getAngle("maxPhi", 2 * M_PI),
                              (envelopeParams.getNodes("InnerPoints/point").size() > 0)
                             );

      for (const GearDir& point : envelopeParams.getNodes("InnerPoints/point")) {
        pair<double, double> ZXPoint(point.getLength("z"), point.getLength("x"));
        envelope.getInnerPoints().push_back(ZXPoint);
      }
      for (const GearDir& point : envelopeParams.getNodes("OuterPoints/point")) {
        pair<double, double> ZXPoint(point.getLength("z"), point.getLength("x"));
        envelope.getOuterPoints().push_back(ZXPoint);
      }
      ftlGeometryPar.setEnvelope(envelope);

      // Read alignment for detector m_prefix ('VTX' or 'SVD')
      string pathAlign = (boost::format("Align[@component='%1%']/") % m_prefix).str();
      GearDir paramsAlign(GearDir(content, "Alignment/"), pathAlign);
      if (!paramsAlign) {
        B2WARNING("Could not find alignment parameters for component " << m_prefix);
        return ftlGeometryPar;
      }
      ftlGeometryPar.getAlignmentMap()[m_prefix] = VXDAlignmentPar(paramsAlign.getLength("du"),
                                                   paramsAlign.getLength("dv"),
                                                   paramsAlign.getLength("dw"),
                                                   paramsAlign.getAngle("alpha"),
                                                   paramsAlign.getAngle("beta"),
                                                   paramsAlign.getAngle("gamma")
                                                                  );

      //Read the definition of all sensor types
      GearDir components(content, "Components/");
      for (const GearDir& paramsSensor : components.getNodes("Sensor")) {
        string sensorTypeID = paramsSensor.getString("@type");

        VXDGeoSensorPar sensor(paramsSensor.getString("Material"),
                               paramsSensor.getString("Color", ""),
                               paramsSensor.getLength("width"),
                               paramsSensor.getLength("width2", 0),
                               paramsSensor.getLength("length"),
                               paramsSensor.getLength("height"),
                               paramsSensor.getAngle("angle", 0),
                               paramsSensor.getBool("@slanted", false)
                              );
        sensor.setActive(VXDGeoComponentPar(
                           paramsSensor.getString("Material"),
                           paramsSensor.getString("Active/Color", "#f00"),
                           paramsSensor.getLength("Active/width"),
                           paramsSensor.getLength("Active/width2", 0),
                           paramsSensor.getLength("Active/length"),
                           paramsSensor.getLength("Active/height")
                         ), VXDGeoPlacementPar(
                           "Active",
                           paramsSensor.getLength("Active/u"),
                           paramsSensor.getLength("Active/v"),
                           paramsSensor.getString("Active/w", "center"),
                           paramsSensor.getLength("Active/woffset", 0)
                         ));

        FTLSensorInfoPar* ftlInfo = readSensorInfo(GearDir(paramsSensor, "Active"));
        sensor.setSensorInfo(ftlInfo);
        sensor.setComponents(getSubComponents(paramsSensor));
        ftlGeometryPar.getSensorMap()[sensorTypeID] = sensor;
        ftlGeometryPar.getSensorInfos().push_back(ftlInfo);
      }

      //Build all ladders including Sensors
      GearDir support(content, "Support/");
      readHalfShellSupport(support, ftlGeometryPar);

      for (const GearDir& shell : content.getNodes("HalfShell")) {

        string shellName = m_prefix + "." + shell.getString("@name");
        string pathShell = (boost::format("Align[@component='%1%']/") % shellName).str();
        GearDir paramsShell(GearDir(content, "Alignment/"), pathShell);
        if (!paramsShell) {
          B2WARNING("Could not find alignment parameters for component " << shellName);
          return ftlGeometryPar;
        }
        ftlGeometryPar.getAlignmentMap()[shellName] = VXDAlignmentPar(paramsShell.getLength("du"),
                                                      paramsShell.getLength("dv"),
                                                      paramsShell.getLength("dw"),
                                                      paramsShell.getAngle("alpha"),
                                                      paramsShell.getAngle("beta"),
                                                      paramsShell.getAngle("gamma")
                                                                     );

        VXDHalfShellPar halfShell(shell.getString("@name"), shell.getAngle("shellAngle", 0));

        for (const GearDir& layer : shell.getNodes("Layer")) {
          int layerID = layer.getInt("@id");

          readLadder(layerID, components, ftlGeometryPar);

          //Loop over defined ladders
          for (const GearDir& ladder : layer.getNodes("Ladder")) {
            int ladderID = ladder.getInt("@id");
            double phi = ladder.getAngle("phi", 0);
            double shiftR = ladder.getLength("shiftR", 0) / Unit::mm;
            double shiftZ = ladder.getLength("shiftZ", 0) / Unit::mm;
            readLadderComponents(layerID, ladderID, content, ftlGeometryPar);
            halfShell.addLadderStaggered(layerID, ladderID,  phi, shiftR, shiftZ);
          }
        }
        ftlGeometryPar.getHalfShells().push_back(halfShell);
      }

      //Create diamond radiation sensors if defined and in background mode
      GearDir radiationDir(content, "RadiationSensors");
      if (ftlGeometryPar.getGlobalParams().getActiveChips() &&  radiationDir) {
        VXDGeoRadiationSensorsPar radiationSensors(
          m_prefix,
          radiationDir.getBool("insideEnvelope"),
          radiationDir.getLength("width"),
          radiationDir.getLength("length"),
          radiationDir.getLength("height"),
          radiationDir.getString("material")
        );

        //Add radiation sensor positions
        for (GearDir& position : radiationDir.getNodes("position")) {
          VXDGeoRadiationSensorsPositionPar diamonds(position.getLength("z"),
                                                     position.getLength("radius"),
                                                     position.getAngle("theta")
                                                    );

          //Loop over all phi positions
          for (GearDir& sensor : position.getNodes("phi")) {
            //Add sensor with angle and id
            diamonds.addSensor(sensor.getInt("@id"), sensor.getAngle());
          }
          radiationSensors.addPosition(diamonds);
        }
        ftlGeometryPar.setRadiationSensors(radiationSensors);
      }

      return ftlGeometryPar;
    }

    void GeoFTLCreator::readHalfShellSupport(const GearDir& support, FTLGeometryPar& ftlGeometryPar)
    {
      if (!support) return;

      for (const GearDir& params : support.getNodes("HalfShell/RotationSolid")) {

        VXDRotationSolidPar rotationSolidPar(params.getString("Name", ""),
                                             params.getString("Material", "Air"),
                                             params.getString("Color", ""),
                                             params.getAngle("minPhi", 0),
                                             params.getAngle("maxPhi", 2 * M_PI),
                                             (params.getNodes("InnerPoints/point").size() > 0)
                                            );

        for (const GearDir& point : params.getNodes("InnerPoints/point")) {
          pair<double, double> ZXPoint(point.getLength("z"), point.getLength("x"));
          rotationSolidPar.getInnerPoints().push_back(ZXPoint);
        }
        for (const GearDir& point : params.getNodes("OuterPoints/point")) {
          pair<double, double> ZXPoint(point.getLength("z"), point.getLength("x"));
          rotationSolidPar.getOuterPoints().push_back(ZXPoint);
        }
        ftlGeometryPar.getRotationSolids().push_back(rotationSolidPar);
      }

      for (const GearDir& endflange : support.getNodes("Endflange")) {
        VXDPolyConePar endflangePar(
          endflange.getString("@name"),
          endflange.getString("Material", "Air"),
          endflange.getAngle("minPhi", 0),
          endflange.getAngle("maxPhi", 2 * M_PI),
          (endflange.getNodes("Cutout").size() > 0),
          endflange.getLength("Cutout/width", 0.),
          endflange.getLength("Cutout/height", 0.),
          endflange.getLength("Cutout/depth", 0.)
        );

        for (const GearDir& plane : endflange.getNodes("Plane")) {
          VXDPolyConePlanePar planePar(
            plane.getLength("posZ"),
            plane.getLength("innerRadius"),
            plane.getLength("outerRadius")
          );
          endflangePar.getPlanes().push_back(planePar);
        }
        ftlGeometryPar.getEndflanges().push_back(endflangePar);
      }

      // Cout outs for endflanges
      ftlGeometryPar.setNCutOuts(support.getInt("Cutout/count"));
      ftlGeometryPar.setCutOutWidth(support.getLength("Cutout/width"));
      ftlGeometryPar.setCutOutHeight(support.getLength("Cutout/height"));
      ftlGeometryPar.setCutOutShift(support.getLength("Cutout/shift"));
      ftlGeometryPar.setCutOutRPhi(support.getLength("Cutout/rphi"));
      ftlGeometryPar.setCutOutStartPhi(support.getAngle("Cutout/startPhi"));
      ftlGeometryPar.setCutOutDeltaPhi(support.getAngle("Cutout/deltaPhi"));

      // //Create Carbon cooling tubes
      // ftlGeometryPar.setNTubes(support.getInt("CarbonTubes/count"));
      // ftlGeometryPar.setTubesMinZ(support.getLength("CarbonTubes/minZ"));
      // ftlGeometryPar.setTubesMaxZ(support.getLength("CarbonTubes/maxZ"));
      // ftlGeometryPar.setTubesMinR(support.getLength("CarbonTubes/innerRadius"));
      // ftlGeometryPar.setTubesMaxR(support.getLength("CarbonTubes/outerRadius"));
      // ftlGeometryPar.setTubesRPhi(support.getLength("CarbonTubes/rphi"));
      // ftlGeometryPar.setTubesStartPhi(support.getAngle("CarbonTubes/startPhi"));
      // ftlGeometryPar.setTubesDeltaPhi(support.getAngle("CarbonTubes/deltaPhi"));
      // ftlGeometryPar.setTubesMaterial(support.getString("CarbonTubes/Material", "Carbon"));

      return;
    }

    void GeoFTLCreator::createGeometry(const FTLGeometryPar& parameters, G4LogicalVolume& topVolume, geometry::GeometryTypes)
    {

      m_activeStepSize = parameters.getGlobalParams().getActiveStepSize() / Unit::mm;
      m_activeChips = parameters.getGlobalParams().getActiveChips();
      m_seeNeutrons = parameters.getGlobalParams().getSeeNeutrons();
      m_onlyPrimaryTrueHits = parameters.getGlobalParams().getOnlyPrimaryTrueHits();
      m_distanceTolerance = parameters.getGlobalParams().getDistanceTolerance();
      m_electronTolerance = parameters.getGlobalParams().getElectronTolerance();
      m_minimumElectrons = parameters.getGlobalParams().getMinimumElectrons();
      m_onlyActiveMaterial = parameters.getGlobalParams().getOnlyActiveMaterial();
      m_defaultMaterial = parameters.getGlobalParams().getDefaultMaterial();

      G4Material* material = Materials::get(m_defaultMaterial);
      if (!material) B2FATAL("Default Material of VXD, '" << m_defaultMaterial << "', could not be found");


      //Build envelope
      G4LogicalVolume* envelope(0);
      G4VPhysicalVolume* physEnvelope{nullptr};
      if (!parameters.getEnvelope().getExists()) {
        B2INFO("Could not find definition for " + m_prefix + " Envelope, placing directly in top volume");
        envelope = &topVolume;
      } else {
        double minZ(0), maxZ(0);
        G4Polycone* envelopeCone = geometry::createRotationSolid("Envelope",
                                                                 parameters.getEnvelope().getInnerPoints(),
                                                                 parameters.getEnvelope().getOuterPoints(),
                                                                 parameters.getEnvelope().getMinPhi(),
                                                                 parameters.getEnvelope().getMaxPhi(),
                                                                 minZ, maxZ
                                                                );
        envelope = new G4LogicalVolume(envelopeCone, material, m_prefix + ".Envelope");
        setVisibility(*envelope, false);
        physEnvelope = new G4PVPlacement(getAlignment(parameters.getAlignment(m_prefix)), envelope, m_prefix + ".Envelope",
                                         &topVolume, false, 1);
      }

      //Read the definition of all sensor types
      for (const pair<const string, VXDGeoSensorPar>& typeAndSensor : parameters.getSensorMap()) {
        const string& sensorTypeID = typeAndSensor.first;
        const VXDGeoSensorPar& paramsSensor = typeAndSensor.second;
        VXDGeoSensor sensor(
          paramsSensor.getMaterial(),
          paramsSensor.getColor(),
          paramsSensor.getWidth() / Unit::mm,
          paramsSensor.getWidth2() / Unit::mm,
          paramsSensor.getLength() / Unit::mm,
          paramsSensor.getHeight() / Unit::mm,
          paramsSensor.getSlanted()
        );
        sensor.setActive(VXDGeoComponent(
                           paramsSensor.getMaterial(),
                           paramsSensor.getActiveArea().getColor(),
                           paramsSensor.getActiveArea().getWidth() / Unit::mm,
                           paramsSensor.getActiveArea().getWidth2() / Unit::mm,
                           paramsSensor.getActiveArea().getLength() / Unit::mm,
                           paramsSensor.getActiveArea().getHeight() / Unit::mm
                         ), VXDGeoPlacement(
                           "Active",
                           paramsSensor.getActivePlacement().getU() / Unit::mm,
                           paramsSensor.getActivePlacement().getV() / Unit::mm,
                           paramsSensor.getActivePlacement().getW(),
                           paramsSensor.getActivePlacement().getWOffset() / Unit::mm
                         ));
        sensor.setSensorInfo(createSensorInfo(paramsSensor));

        vector<VXDGeoPlacement> subcomponents;
        for (const VXDGeoPlacementPar& component : paramsSensor.getComponents()) {
          subcomponents.push_back(VXDGeoPlacement(
                                    component.getName(),
                                    component.getU() / Unit::mm,
                                    component.getV() / Unit::mm,
                                    component.getW(),
                                    component.getWOffset() / Unit::mm
                                  ));
        }
        sensor.setComponents(subcomponents);
        m_sensorMap[sensorTypeID] = sensor;
      }

      //Read the component cache from DB
      for (const string& name : parameters.getComponentInsertOder()) {
        if (m_componentCache.find(name) != m_componentCache.end()) {
          // already created due to being a sub component of a previous
          // component. Seems fishy since the information of this component
          // is in the db at least twice so we could run into
          // inconsistencies.
          B2WARNING("Component " << name << " already created from previous subcomponents, should not be here");
          continue;
        }
        const VXDGeoComponentPar& paramsComponent = parameters.getComponent(name);
        VXDGeoComponent  c(
          paramsComponent.getMaterial(),
          paramsComponent.getColor(),
          paramsComponent.getWidth() / Unit::mm,
          paramsComponent.getWidth2() / Unit::mm,
          paramsComponent.getLength() / Unit::mm,
          paramsComponent.getHeight() / Unit::mm
        );
        double angle  = paramsComponent.getAngle();


        if (c.getWidth() <= 0 || c.getLength() <= 0 || c.getHeight() <= 0) {
          B2DEBUG(100, "One dimension empty, using auto resize for component");
        } else {
          G4VSolid* solid = createTrapezoidal(m_prefix + "." + name, c.getWidth(), c.getWidth2(), c.getLength(), c.getHeight(), angle);
          c.setVolume(new G4LogicalVolume(solid, Materials::get(c.getMaterial()), m_prefix + "." + name));
        }

        vector<VXDGeoPlacement> subComponents;
        for (const VXDGeoPlacementPar& paramsSubComponent : paramsComponent.getSubComponents()) {
          subComponents.push_back(VXDGeoPlacement(
                                    paramsSubComponent.getName(),
                                    paramsSubComponent.getU()  / Unit::mm,
                                    paramsSubComponent.getV()  / Unit::mm,
                                    paramsSubComponent.getW(),
                                    paramsSubComponent.getWOffset()  / Unit::mm
                                  ));

        }

        createSubComponents(m_prefix + "." + name, c, subComponents);
        if (m_activeChips &&  parameters.getSensitiveChipID(name) >= 0) {
          int chipID = parameters.getSensitiveChipID(name);
          B2DEBUG(50, "Creating BkgSensitiveDetector for component " << name << " with chipID " <<  chipID);
          BkgSensitiveDetector* sensitive = new BkgSensitiveDetector(m_prefix.c_str(), chipID);
          c.getVolume()->SetSensitiveDetector(sensitive);
          m_sensitive.push_back(sensitive);
        }

        m_componentCache[name] = c;
      }

      //Build all ladders including Sensors
      VXD::GeoVXDAssembly shellSupport = createHalfShellSupport(parameters);

      //const std::vector<VXDHalfShellPar>& HalfShells = parameters.getHalfShells();
      for (const VXDHalfShellPar& shell : parameters.getHalfShells()) {
        string shellName =  shell.getName();
        m_currentHalfShell = m_prefix + "." + shellName;
        G4Transform3D shellAlignment = getAlignment(parameters.getAlignment(m_currentHalfShell));

        // Remember shell coordinate system (into which ladders are inserted)
        VXD::GeoCache::getInstance().addHalfShellPlacement(m_halfShellVxdIDs[m_currentHalfShell], shellAlignment);

        //Place shell support
        double shellAngle = shell.getShellAngle(); // Only used to move support, not active volumes!
        if (!m_onlyActiveMaterial) shellSupport.place(envelope, shellAlignment * G4RotateZ3D(shellAngle));

        //const std::map< int, std::vector<std::pair<int, double>> >& Layers = shell.getLayers();
        for (const std::pair<const int, std::vector<std::tuple<int, double, double, double>> >& layer : shell.getLayersStaggered()) {
          int layerID = layer.first;
          const std::vector<std::tuple<int, double, double, double>>& Ladders = layer.second;


          setCurrentLayer(layerID, parameters);

          //Place Layer support
          VXD::GeoVXDAssembly layerSupport = createLayerSupport();
          if (!m_onlyActiveMaterial) layerSupport.place(envelope, shellAlignment * G4RotateZ3D(shellAngle));
          VXD::GeoVXDAssembly ladderSupport = createLadderSupport();

          //Loop over defined ladders
          for (const std::tuple<int, double, double, double>& ladder : Ladders) {
            int ladderID = std::get<0>(ladder);
            double phi = std::get<1>(ladder);
            double shiftR = std::get<2>(ladder);
            double shiftZ = std::get<3>(ladder);

            G4Transform3D ladderPlacement = placeLadder(ladderID, phi, envelope, shellAlignment, parameters, shiftR, shiftZ);
            if (!m_onlyActiveMaterial) ladderSupport.place(envelope, ladderPlacement);
          }

        }
      }

      //Now build cache with all transformations
      if (physEnvelope) {
        VXD::GeoCache::getInstance().findVolumes(physEnvelope);
      } else {
        //create a temporary placement of the top volume.
        G4PVPlacement topPlacement(nullptr, G4ThreeVector(0, 0, 0), &topVolume,
                                   "temp_Top", nullptr, false, 1, false);
        //and search for all VXD sensitive sensors within
        VXD::GeoCache::getInstance().findVolumes(&topPlacement);
      }

      //Create diamond radiation sensors if defined and in background mode
      if (m_activeChips) {
        if (parameters.getRadiationSensors().getSubDetector() == "") {
          B2DEBUG(10, "Apparently no radiation sensors defined, skipping");
        } else {
          createDiamonds(parameters.getRadiationSensors(), topVolume, *envelope);
        }
      }
    }

    VXD::SensitiveDetectorBase* GeoFTLCreator::createSensitiveDetector(VxdID sensorID, const VXDGeoSensor& sensor,
        const VXDGeoSensorPlacement& placement __attribute__((unused)))
    {
      SensorInfo* sensorInfo = new SensorInfo(dynamic_cast<const SensorInfo&>(*sensor.getSensorInfo()));
      sensorInfo->setID(sensorID);
      SensitiveDetector* sensitive = new SensitiveDetector(sensorInfo);
      return sensitive;
    }

    VXD::GeoVXDAssembly GeoFTLCreator::createLayerSupport() { return VXD::GeoVXDAssembly(); }

    VXD::GeoVXDAssembly GeoFTLCreator::createLadderSupport() { return VXD::GeoVXDAssembly(); }

    VXD::GeoVXDAssembly GeoFTLCreator::createHalfShellSupport(const FTLGeometryPar& parameters)
    {
      VXD::GeoVXDAssembly supportAssembly;

      if (!parameters.getBuildSupport()) return supportAssembly;

      // Create the RotationSolids
      const std::vector<VXDRotationSolidPar>& RotationSolids = parameters.getRotationSolids();
      for (const VXDRotationSolidPar& component : RotationSolids) {

        double minZ(0), maxZ(0);
        string name = component.getName();
        string material = component.getMaterial();

        G4Polycone* solid = geometry::createRotationSolid(name,
                                                          component.getInnerPoints(),
                                                          component.getOuterPoints(),
                                                          component.getMinPhi(),
                                                          component.getMaxPhi(),
                                                          minZ, maxZ
                                                         );

        G4LogicalVolume* volume = new G4LogicalVolume(
          solid, geometry::Materials::get(material), m_prefix + ". " + name);
        geometry::setColor(*volume, component.getColor());
        supportAssembly.add(volume);
      }

      // Create the Endlanges
      const std::vector<VXDPolyConePar> Endflanges = parameters.getEndflanges();
      for (const VXDPolyConePar& endflange : Endflanges) {

        double minZ(0), maxZ(0);
        string name = endflange.getName();

        // Create a polycone
        double minPhi = endflange.getMinPhi();
        double dPhi   = endflange.getMaxPhi() - minPhi;
        int nPlanes = endflange.getPlanes().size();
        if (nPlanes < 2) {
          B2ERROR("Polycone needs at least two planes");
          return supportAssembly;
        }
        std::vector<double> z(nPlanes, 0);
        std::vector<double> rMin(nPlanes, 0);
        std::vector<double> rMax(nPlanes, 0);
        int index(0);
        minZ = numeric_limits<double>::infinity();
        maxZ = -numeric_limits<double>::infinity();

        const std::vector<VXDPolyConePlanePar> Planes = endflange.getPlanes();
        for (const VXDPolyConePlanePar& plane : Planes) {
          z[index]    = plane.getPosZ() / Unit::mm;
          minZ = min(minZ, z[index]);
          maxZ = max(maxZ, z[index]);
          rMin[index] = plane.getInnerRadius() / Unit::mm;
          rMax[index] = plane.getOuterRadius() / Unit::mm;
          ++index;
        }

        G4VSolid* supportCone = new G4Polycone(name, minPhi, dPhi, nPlanes, z.data(), rMin.data(), rMax.data());


        //Cutout boxes to make place for modules

        //We have the z dimensions of the polycon. Let's
        //add 1mm on each side to make sure we don't run into problems when the
        //surfaces match
        minZ -= 1. / Unit::mm;
        maxZ += 1. / Unit::mm;


        //Now get the number of cutouts and their size/position/angle
        int nCutouts  = parameters.getNCutOuts();
        double sizeX  = parameters.getCutOutWidth() / Unit::mm / 2.;
        double sizeY  = parameters.getCutOutHeight() / Unit::mm / 2.;
        double sizeZ  = (maxZ - minZ) / 2.;
        G4ThreeVector origin(
          parameters.getCutOutShift() / Unit::mm,
          parameters.getCutOutRPhi() / Unit::mm,
          minZ + sizeZ
        );

        double phi0   = parameters.getCutOutStartPhi();
        double dphi   = parameters.getCutOutDeltaPhi();
        for (int i = 0; i < nCutouts; ++i) {
          G4Box* box = new G4Box("Cutout", sizeX, sizeY, sizeZ);
          G4Transform3D placement = G4RotateZ3D(phi0 + i * dphi) * G4Translate3D(origin);
          supportCone = new G4SubtractionSolid("FTL Support endflange", supportCone, box, placement);
        }


        string materialName = endflange.getMaterial();
        G4Material* material = geometry::Materials::get(materialName);
        if (!material) B2FATAL("Material '" << materialName << "', required by FTL component " << name << ", could not be found");

        G4LogicalVolume* volume = new G4LogicalVolume(supportCone, material, name);
        geometry::setColor(*volume, "#ccc4");
        supportAssembly.add(volume);

      }


      // //Create Carbon cooling tubes
      // {
      //   int nTubes    = parameters.getNTubes();
      //   double minZ   = parameters.getTubesMinZ() / Unit::mm;
      //   double maxZ   = parameters.getTubesMaxZ() / Unit::mm;
      //   double minR   = parameters.getTubesMinR() / Unit::mm;
      //   double maxR   = parameters.getTubesMaxR() / Unit::mm;
      //   double sizeZ  = (maxZ - minZ) / 2.;
      //   double shiftX = parameters.getTubesRPhi() / Unit::mm;
      //   double shiftY = 0;
      //   double shiftZ = minZ + sizeZ;
      //   double phi0   = parameters.getTubesStartPhi();
      //   double dphi   = parameters.getTubesDeltaPhi();
      //   string material = parameters.getTubesMaterial();

      //   G4Tubs* tube = new G4Tubs("CarbonTube", minR, maxR, sizeZ, 0, 2 * M_PI);
      //   G4LogicalVolume* tubeVol = new G4LogicalVolume(tube, geometry::Materials::get(material), "CarbonTube");
      //   geometry::setColor(*tubeVol, "#000");
      //   for (int i = 0; i < nTubes; ++i) {
      //     G4Transform3D placement = G4RotateZ3D(phi0 + i * dphi) * G4Translate3D(shiftX, shiftY, shiftZ);
      //     supportAssembly.add(tubeVol, placement);
      //   }
      // }

      return supportAssembly;
    }


  }
}
