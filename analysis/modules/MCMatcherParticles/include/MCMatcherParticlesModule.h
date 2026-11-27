/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#pragma once

#include <framework/core/Module.h>

// framework - DataStore
#include <framework/datastore/StoreArray.h>
#include <framework/datastore/StoreObjPtr.h>

// dataobjects
#include <mdst/dataobjects/MCParticle.h>
#include <analysis/dataobjects/Particle.h>
#include <analysis/dataobjects/ParticleList.h>
#include <analysis/utility/PCmsLabTransform.h>

#include <string>
#include <vector>
#include <Math/LorentzRotation.h>


namespace Belle2 {

  /**
   * MC matching module: module performs MC matching (sets the relation Particle -> MCParticle) for all particles
   * and its (grand)^N-daughter particles in the user-specified ParticleList. The MC matching algorithm is implemented
   * in the MCMatching namespace.
   *
   * In addition to the usual mc matching algorithm the module can run also loose mc matching. The difference between
   * loose and normal mc matching algorithm is that the loose algorithm will find the common mother of the majority of
   * daughter particles while the normal algorithm finds the common mother of all daughters. In the case one of the
   * daughters has no generated mother (or mc association) the normal mc matching algorithm will tag such candidate
   * as background (no mc match), while the loose algorithm will find the common mother of remaining daughters. This
   * is useful for identifying for example self cross-feed candidates, where usually one of the photons is wrong,
   * but the rest of the decay chain is correctly reconstructed. The results of loose mc matching algorithm are
   * stored to the following extraInfo items:
   * - looseMCMotherPDG: PDG code of most common mother
   * - looseMCMotherIndex: 1-based StoreArray<MCParticle> index of most common mother
   * - looseMCWrongDaughterN: number of daughters that don't originate from the most
   *                          common mother
   * - looseMCWrongDaughterPDG: PDG code of the daughter that doesn't originate from
   *                            the most common mother
   *                            (only if looseMCWrongDaughterN = 1)
   * - looseMCWrongDaughterBiB: 1 if the wrong daughter is Beam Induced Background
   *                            Particle
   *
   * In addition can perform tag matching for (ccbar) tags, requires that normal MC matching has already
   * been performed and set relations. The results of (ccbar) tag matching algorithm are stored to the following extraInfo items:
   * - ccbarTagSignal: packed integer: status + 10*min(NextraFSP,9) + 100*(Nleft).
   * - ccbarTagMCpdg: PDG code of (charm) hadron outside tag (signal side).
   * - ccbarTagMCpdgMother: PDG code of the mother of that hadron.
   * - ccbarTagNleft: number of primary MC particles left outside the tag & signal (composites have priority, FSR/Photos are separate).
   * - ccbarTagNextraFSP: number of tag final-state particles that could not be assigned to an MC particle.
   * - ccbarTagSignalStatus: status of the signal particle (charge conjugate of the tag PDG): 0 not in the event,
   *   1 one fully outside the tag, 2 partially absorbed and 3 fully absorbed by the tag.
   * - ccbarTagNwoMC, ccbarTagNwoMCMother, ccbarTagNnoAllMother: number of direct daughters without MC match, without MC mother.
   *   and not descending from the allMother (sub-tag counts are added).
   * - ccbarTagNmissGamma, ccbarTagNmissNeutrino, ccbarTagNdecayInFlight: number of direct daughters with the
   *   respective mc error bit set (one daughter can count in several categories; missing resonance is ignored).
   * - ccbarTagNsevereMCError: number of direct daughters with any other mc error bit set.
   * - ccbarTagNmissRecoDaughters: number of direct daughters with any mc error except missing resonance.
   * - ccbarTagNleft1stPDG, ccbarTagNleft2ndPDG: PDG of the heaviest and second heaviest of the MC particles left outside the tag & signal.
   * - ccbarTagNISR, ccbarTagEISR: number and total CMS-frame energy of ISR photons in the event.
   * - ccbarTagAllMotherMass: mass of the AllMother MC particle.
   * - ccbarTagSigAbsN, ccbarTagSigAbsE, ccbarTagSigAbsFrac: number, total CMS energy, and energy fraction absorbed from signal side.
   * - ccbarTagNleftSignal/Nu/Neutral/Gamma/Other: number of particles left outside the tag & signal, split into different categories.
   * - ccbarTagNFSROut, ccbarTagEFSROut: number and total CMS-frame energy of FSR photons not matched to the tag and not from the signal side.
   * - ccbarTagNPhotosOut, ccbarTagEPhotosOut: same for PHOTOS photons.
   * - ccbarTagAllMotherPDG: PDG code of the allMother.
   */
  class MCMatcherParticlesModule : public Module {

  public:

    /**
     * Constructor
     */
    MCMatcherParticlesModule();

    /**
     * Initialize the Module.
     * This method is called at the beginning of data processing.
     */
    virtual void initialize() override;

    /**
     * Event processor.
     */
    virtual void event() override;

  private:

    std::string m_listName;  /**< steering variable: name of the input ParticleList */
    StoreObjPtr<ParticleList> m_plist; /**< the input ParticleList. */
    StoreArray<MCParticle> m_mcparticles; /**< the array of MCParticles. */
    StoreArray<Particle> m_particles; /**< the array of Particles. */

    ROOT::Math::LorentzRotation m_labToCms; /**< CMS rotation. */
    const MCParticle* m_allMother = nullptr; /**< allMother in event. */
    int m_nISR = 0; /**< number of ISR in event. */
    double m_eISR = 0; /**< CMS energy of ISR in event. */

    bool m_looseMatching; /**< perform loose mc matching */
    bool m_ccbarTagMatching; /**< perform ccbar tag matching */

    /**
     * Finds common mother of the majority of daughters. The results are stored to extraInfo.
     */
    void setLooseMCMatch(const Particle* particle);


    /**
     * returns 1 if the eventParticle daughters were all caught in recParticles, 2 if partially and 0 if none.
     * it is used to check if a signal particle is still left on the signal side of the event (what is not caught by the tag side).
     */
    static int ccbarTagPartialHelper(
      const MCParticle* mcParticle,
      std::vector<const MCParticle*>& fspMC,
      std::vector<const MCParticle*>& missedParticles
    );

    /**
     * returns 1 if the mcParticle daughters were all caught in tag, 2 if partially and 0 if none.
     * it is used to check what if the signal side particle has been particle absorbed in the tag.
     */
    int ccbarTagPartialHelper(
      const MCParticle* mcParticle,
      const std::vector<const MCParticle*>& fspMC,
      int* sigAbsN = nullptr, double* sigAbsE = nullptr
    );

    /**
     * Investigates the composition of the tag and remaining signal side and saves the inforamtion to extraInfo.
     */
    void setCCbarTagMatch(const Particle* particle);
  };
}
