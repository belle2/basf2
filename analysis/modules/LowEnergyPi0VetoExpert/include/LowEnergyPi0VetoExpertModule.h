/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#pragma once

/* Analysis headers. */
#include <analysis/dataobjects/ParticleList.h>

/* Basf2 headers. */
#include <framework/core/Module.h>
#include <framework/database/DBObjPtr.h>
#include <framework/datastore/StoreObjPtr.h>

/* C++ headers. */
#include <string>

namespace Belle2 {
  class DatabaseRepresentationOfWeightfile;
  class Particle;
  namespace MVA {
    class Expert;
    class SingleDataset;
    class Weightfile;
  }

  /**
   * Calculation of low-energy pi0 veto value.
   */
  class LowEnergyPi0VetoExpertModule : public Module {

  public:

    /**
     * Constructor.
     */
    LowEnergyPi0VetoExpertModule();

    /**
     * Destructor.
     */
    ~LowEnergyPi0VetoExpertModule() override;

    /**
     * Initializer.
     */
    void initialize() override;

    /**
     * Called when entering a new run.
     */
    void beginRun() override;

    /**
     * This method is called for each event.
     */
    void event() override;

    /**
     * This method is called at the end of the event processing.
     */
    void terminate() override;

  private:

    /**
     * Initialize mva expert, dataset and features
     * Called every time the weightfile in the database changes in begin run
     */
    void init_mva(MVA::Weightfile& weightfile);

    /**
     * Check whether the necessary extra info is available.
     *
     * @param[in] gamma Gamma.
     */
    static void checkExtraInfo(const Particle* gamma);

    /**
     * Get maximum veto value over all gamma pairs including the photon gamma1.
     * If pi0Gamma is not nullptr, then it is excluded from the search.
     * @param[in] gamma1   This photon.
     * @param[in] pi0Gamma Photon to be excluded (other pi0 daughter).
     */
    float getMaximumVeto(const Particle* gamma1, const Particle* pi0Gamma);

    /**
     * Calculate veto for pi0 daughter photons
     * (maximum over all pairs excluding this pi0).
     * If false, the veto is calculated for photons.
     */
    bool m_VetoPi0Daughters;

    /** Gamma particle list name. */
    std::string m_GammaListName;

    /** Pi0 particle list name. */
    std::string m_Pi0ListName;

    /** Gamma candidates. */
    StoreObjPtr<ParticleList> m_ListGamma;

    /** Pi0 candidates. */
    StoreObjPtr<ParticleList> m_ListPi0;

    /** Database identifier or file used to load the weights. */
    std::string m_identifier = "LowEnergyPi0Veto";

    /** Whether neural network has Zernike MVA. */
    bool m_hasZernikeMVA = false;

    /** Whether neural network has beam-background suppression. */
    bool m_hasBeamBackgroundSuppression = false;

    /** Database pointer to the database representation of the weightfile. */
    std::unique_ptr<DBObjPtr<DatabaseRepresentationOfWeightfile>> m_weightfile_representation;

    /** Pointer to the current MVA expert. */
    std::unique_ptr<MVA::Expert> m_expert;

    /** Pointer to the current dataset. */
    std::unique_ptr<MVA::SingleDataset> m_dataset;

  };

}
