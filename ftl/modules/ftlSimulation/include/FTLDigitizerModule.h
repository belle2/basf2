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
#include <ftl/dataobjects/FTLDigit.h>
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

    /** Time assigned to charge without timing information (noise) */
    constexpr double c_noTime = FTLDigit::c_noTime;

    /** True if the time is a real time and not the c_noTime marker */
    inline bool hasTime(double time) { return time < c_noTime - 1.0; }

    /** Charge arriving at one pixel at one time, with its particle and truehit contributions */
    struct Deposit {
      /** Type to store contributions to pixel charge by different particles */
      typedef std::map<RelationElement::index_type, RelationElement::weight_type> relations_map;
      /** charge in electrons */
      double charge = 0;
      /** particle contributions to the charge */
      relations_map particles;
      /** truehit contributions to the charge */
      relations_map truehits;
    };

    /**
     * One readout hit of a pixel: all deposits the front-end cannot resolve in time,
     * because each one arrived less than the double-hit resolution after the previous one.
     */
    struct Pulse : public Deposit {
      /** arrival time of the first deposit */
      double firstTime = c_noTime;
      /** arrival time of the latest deposit, the pile-up window is counted from it */
      double lastTime = c_noTime;
      /** time at which the accumulated charge crosses the threshold (leading edge) */
      double thresholdTime = c_noTime;
      /** Time of the hit: the threshold crossing, or the first deposit if the
       * collected charge alone is below threshold (only noise can lift it above) */
      double time() const { return hasTime(thresholdTime) ? thresholdTime : firstTime; }
    };

    /** Class representing the charge and particle contributions for one pixel */
    class DigitValue {
    public:
      /** Type to store contributions to pixel charge by different particles */
      typedef Deposit::relations_map relations_map;
      /** Add charge to the pixel
       * @param charge charge in electrons to be added
       * @param time arrival time of the charge, c_noTime for noise
       * @param particle Index of the particle contributing the charge, -1 for no particle/noise
       * @param truehit Index of the truehit the charge belongs to, -1 for none
       */
      void add(double charge, double time = c_noTime, int particle = -1, int truehit = -1)
      {
        // All electron groups of one SimHit carry the time of the SimHit,
        // so they are summed into the same deposit.
        Deposit& deposit = m_deposits[time];
        deposit.charge += charge;
        if (particle >= 0) deposit.particles[particle] += charge;
        if (truehit >= 0) deposit.truehits[truehit] += charge;
      }
      /**
       * Group the deposits into the hits the front-end records. A deposit arriving less than
       * doubleHitResolution after the previous deposit of the same hit piles up on it: its charge
       * is added and the hit keeps its leading edge. A later deposit starts a new hit.
       * Deposits without time (noise) pile up on the latest hit.
       * @param doubleHitResolution minimum time between two deposits to be recorded as separate hits
       * @param threshold charge in electrons at which the discriminator fires (sets the hit time)
       * @return the hits of the pixel, ordered in time
       */
      std::vector<Pulse> pulses(double doubleHitResolution, double threshold) const;
    protected:
      /** deposits keyed and ordered by arrival time */
      std::map<double, Deposit> m_deposits;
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
      /** Minimum time between two deposits in one pixel to be recorded as separate hits (ns) */
      double m_doubleHitResolution;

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

