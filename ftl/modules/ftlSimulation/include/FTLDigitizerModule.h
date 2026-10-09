/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#pragma once

#include <framework/core/Module.h>
#include <ftl/dataobjects/FTLSimHit.h>
#include <ftl/geometry/SensorInfo.h>
#include <framework/dataobjects/RelationElement.h>
#include <framework/datastore/StoreObjPtr.h>
#include <TRandom.h>
#include <string>
#include <set>
#include <vector>
#include <boost/array.hpp>

#include <Math/Vector3D.h>

namespace Belle2 {
  /** Namespace to encapsulate code needed for simulation and reconstrucion of the FTL */
  namespace FTL {

    /** Class to represent the coordinates of one pixel */
    class Digit {
    public:
      /** Constructor */
      Digit(unsigned short u = 0, unsigned short v = 0): m_u(u), m_v(v) {}
      /** Comparison operator to provide unique ordering */
      bool operator<(const Digit& b)  const { return v() < b.v() || (v() == b.v() && u() < b.u()); }
      /** Equality operator to check for equality */
      bool operator==(const Digit& b) const { return v() == b.v() && u() == b.u(); }
      /** Return u (column) ID */
      unsigned short u() const { return m_u; }
      /** Return v (row) ID */
      unsigned short v() const { return m_v; }
    protected:
      /** u (column) ID */
      unsigned short m_u;
      /** v (row) ID */
      unsigned short m_v;
    };

    /** Class representing the charge and particle contributions for one pixel */
    class DigitValue {
    public:
      /** Type to store contributions to pixel charge by different particles */
      typedef std::map<RelationElement::index_type, RelationElement::weight_type> relations_map;
      /** Constructor */
      DigitValue(): m_charge(0), m_timeChargeSum(0), m_timeChargeWeight(0) {}
      /** Add charge to the pixel
       * @param charge charge in electrons to be added
       * @param particle Index of the particle contributing the charge, -1 for no particle/noise
       */
      void add(double charge, double time = 999.0, int particle = -1, int truehit = -1)
      {
        if (particle >= 0) m_particles[particle] += charge;
        if (truehit >= 0) m_truehits[truehit] += charge;
        m_charge += charge;
        // accumulate charge-weighted (unsmeared) time; contributions with the
        // 999 sentinel (noise) carry no timing information and are skipped.
        // NOTE: taking min() of per-group smeared times biased the digit time
        // low by 1.5-2 sigma (order statistics of N Gaussians); the single
        // per-digit smear is applied at readout in saveDigits().
        if (time < 998.0) {
          m_timeChargeSum += time * charge;
          m_timeChargeWeight += charge;
        }
      }
      /** Return the charge collected in the pixel */
      double charge() const { return m_charge; }
      /** Return the time of the digit (charge-weighted mean; 999 if untimed) */
      double time() const { return m_timeChargeWeight > 0 ? m_timeChargeSum / m_timeChargeWeight : 999.0; }
      /** Return the map containing all particle contributions to the pixel charge */
      const relations_map& particles() const { return m_particles; }
      /** Return the map containing all truehit contributions to the pixel charge */
      const relations_map& truehits() const { return m_truehits; }
    protected:
      /** charge of the pixel */
      double m_charge;
      /** charge-weighted sum of contribution times */
      double m_timeChargeSum;
      /** total charge carrying timing information */
      double m_timeChargeWeight;
      /** particle contributions to the charge */
      relations_map m_particles;
      /** truehit contributions to the charge */
      relations_map m_truehits;
    };

    /** Map of all hits in one Sensor */
    typedef std::map<Digit, DigitValue> Sensor;
    /** Map of all hits in all Sensors */
    typedef std::map<VxdID, Sensor> Sensors;


    /** The FTL Digitizer module.
     * This module is responsible for converting the simulated energy
     * deposition from Geant4 into real FTL detector response of single pixels.
     */
    class FTLDigitizerModule : public Module {
    public:
      /** Constructor.  */
      FTLDigitizerModule();

      /** Process one FTLSimHit by dividing the step in smaller steps and drifting the charge */
      void processHit();
      /** Drift the charge inside the silicon.
       * This method will drift the charge inside the silicon in two steps:
       * 1. Drift to the potential minimum plane by using vertical drift along the fieldlines
       * 2. Random walk inside the potential minimum until approaching an
       *    internal gate close enough to be caught.
       * 3. Smear the timing info according to the configuration
       * @param position start position of the charge
       * @param electrons number of electrons to drift
       */
      void driftCharge(const ROOT::Math::XYZVector& position, double electrons, double time);
      /** Add pure noise digits to the Sensors */
      void addNoiseDigits();
      /** Calculate the noise contribution to one pixel with given charge.
       * @return the new charge of the pixel.
       */
      double addNoise(const SensorInfo& info, double charge);
      /** Save all digits to the datastore */
      void saveDigits();



      /** Initialize the module and check the parameters */
      void initialize() override final;
      /** Initialize the list of existing FTL Sensors */
      void beginRun() override final;
      /** Digitize one event */
      void event() override final;

    protected:
      /** Name of the collection for the MCParticles */
      std::string m_storeMCParticlesName;
      /** Name of the collection for the FTLDigits */
      std::string m_storeDigitsName;
      /** Name of the collection for the FTLSimhits */
      std::string m_storeSimHitsName;
      /** Name of the collection for the FTLTrueHits */
      std::string m_storeTrueHitsName;
      /** Name of the relation between MCParticles and FTLSimHits */
      std::string m_relMCParticleSimHitName;
      /** Name of the relation between FTLDigits and MCParticles */
      std::string m_relDigitMCParticleName;
      /** Name of the relation between FTLTrueHits and FTLSimHits */
      std::string m_relTrueHitSimHitName;
      /** Name of the relation between FTLDigits and FTLTrueHits */
      std::string m_relDigitTrueHitName;
      /** Flag for using ToT calibration curve*/
      bool m_useTotCalibration;
      /** ToT calibration coefficient A in y = A*x + B - C/(x-T)*/
      float m_totCalibrationA;
      /** ToT calibration coefficient B in y = A*x + B - C/(x-T)*/
      float m_totCalibrationB;
      /** ToT calibration coefficient C in y = A*x + B - C/(x-T)*/
      float m_totCalibrationC;
      /** ToT calibration coefficient T in y = A*x + B - C/(x-T)*/
      float m_totCalibrationT;
      /** Charge collection efficiency. Fraction of deposited charge that is collected*/
      float m_cce;
      /** ToT to DAC conversion factor*/
      float m_tot2Dac;

      /** Structure containing all existing sensors */
      Sensors m_sensors;

      /** Pointer to the FTLSimhit currently digitized */
      const FTLSimHit*   m_currentHit = nullptr;
      /** Index of the particle which caused the current hit */
      int                m_currentParticle = -1;
      /** Index of the TrueHit the current hit belongs to */
      int                m_currentTrueHit = -1;
      /** Pointer to the sensor in which the current hit occured */
      Sensor*            m_currentSensor = nullptr;
      /** Pointer to the SensorInfo of the current sensor */
      const SensorInfo*  m_currentSensorInfo = nullptr;
      /** Current magnetic field */
      ROOT::Math::XYZVector m_currentBField;

    };//end class declaration


  } // end namespace FTL
} // end namespace Belle2

