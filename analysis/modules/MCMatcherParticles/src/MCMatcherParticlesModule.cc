/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#include <analysis/modules/MCMatcherParticles/MCMatcherParticlesModule.h>

// utility
#include <analysis/utility/MCMatching.h>
#include <analysis/utility/AnalysisConfiguration.h>

// map
#include <unordered_map>
#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <limits>
typedef std::unordered_map<unsigned int, unsigned int> CounterMap;

namespace {
  bool isAllMotherPDG(int pdg)
  {
    const int a = std::abs(pdg);
    return a == 23 || a == 553 || a == 100553 || a == 200553 || a == 300553 ||
           a == 9000553 || a == 9010553 || a == 10022;
  }
}

namespace {
  bool isOpenCharm(int pdg)
  {
    const int a = std::abs(pdg);
    const int q1 = (a / 1000) % 10, q2 = (a / 100) % 10, q3 = (a / 10) % 10;
    if (q3 == 0) return false;                        // diquarks and non-hadrons
    if (q1 > 0) return q1 == 4 || q2 == 4 || q3 == 4; // baryons
    return (q2 == 4) != (q3 == 4);                    // mesons: exactly one charm quark
  }
}

using namespace std;
using namespace Belle2;

//-----------------------------------------------------------------
//                 Register module
//-----------------------------------------------------------------

REG_MODULE(MCMatcherParticles);

//-----------------------------------------------------------------
//                 Implementation
//-----------------------------------------------------------------

MCMatcherParticlesModule::MCMatcherParticlesModule() : Module()
{
  setDescription("Performs MC matching (sets relation Particle->MCParticle) for all particles\n"
                 "(and its (grand)^N-daughter particles) in the ParticleList. The relation can\n"
                 "be used in conjunction with MCMatching::MCErrorFlags flags, e.g. using the\n"
                 "isSignal or mcPDG & mcErrors variables.\n"
                 "\n"
                 "In addition to the usual mc matching algorithm the module can run also loose mc\n"
                 "matching. The difference between loose and normal mc matching algorithm is that\n"
                 "the loose algorithm will find the common mother of the majority of daughter\n"
                 "particles while the normal algorithm finds the common mother of all daughters.\n"
                 "The results of loose mc matching algorithm are stored to the following extraInfo\n"
                 "items:\n\n"
                 "- looseMCMotherPDG: PDG code of most common mother\n"
                 "- looseMCMotherIndex: 1-based StoreArray<MCParticle> index of most common mother\n"
                 "- looseMCWrongDaughterN: number of daughters that don't originate from the most"
                 "  common mother\n"
                 "- looseMCWrongDaughterPDG: PDG code of the daughter that doesn't originate from\n"
                 "  the most common mother (only if looseMCWrongDaughterN = 1)\n"
                 "- looseMCWrongDaughterBiB: 1 if the wrong daughter is Beam Induced Background Particle\n"
                 "\n"
                 "Can also perform tag matching for (ccbar) tags. Requires that normal MC\n"
                 "matching has already been performed and set relations. If a tag is built from other\n"
                 "tags, the lists of the sub-tags must be matched first: their counters are propagated to the parent.\n"
                 "Geant4 secondaries are never counted as missed particles, but are searched for particles matched to the tag.\n"
                 "The results of (ccbar) tag matching algorithm are stored to the following extraInfo\n"
                 "items:\n\n"
                 "- ccbarTagSignal: packed integer: status + 10*min(NextraFSP,9) + 100*Nleft.\n"
                 "- ccbarTagMCpdg: PDG code of (charm) hadron outside tag (signal side).\n"
                 "- ccbarTagMCpdgMother: PDG code of the mother of that hadron.\n"
                 "- ccbarTagNleft: number of primary MC particles left outside the tag & signal (composites have priority, FSR/Photos are separate).\n"
                 "- ccbarTagNextraFSP: number of tag final-state particles that could not be assigned to an MC particle.\n"
                 "- ccbarTagSignalStatus: status of the signal particle (charge conjugate of the tag PDG): 0 not in the event,"
                 "  1 one fully outside the tag, 2 partially absorbed and 3 fully absorbed by the tag.\n"
                 "- ccbarTagNwoMC, ccbarTagNwoMCMother, ccbarTagNnoAllMother: number of direct daughters without MC match, without MC mother.\n"
                 "  and not descending from the allMother (sub-tag counts are added).\n"
                 "- ccbarTagNmissGamma, ccbarTagNmissNeutrino, ccbarTagNdecayInFlight: number of direct daughters with the"
                 "  respective mc error bit set (one daughter can count in several categories; missing resonance is ignored).\n"
                 "- ccbarTagNsevereMCError: number of direct daughters with any other mc error bit set.\n"
                 "- ccbarTagNmissRecoDaughters: number of direct daughters with any mc error except missing resonance.\n"
                 "- ccbarTagNleft1stPDG, ccbarTagNleft2ndPDG: PDG of the heaviest and second heaviest of the MC particles left outside the tag & signal.\n"
                 "- ccbarTagNISR, ccbarTagEISR: number and total CMS-frame energy of ISR photons in the event.\n"
                 "- ccbarTagAllMotherMass: mass of the AllMother MC particle.\n"
                 "- ccbarTagSigAbsN, ccbarTagSigAbsE, ccbarTagSigAbsFrac: number, total CMS energy, and energy fraction absorbed from signal side.\n"
                 "- ccbarTagNleftSignal/Nu/Neutral/Gamma/Other: number of particles left outside the tag & signal, split into different categories.\n"
                 "- ccbarTagNFSROut, ccbarTagEFSROut: number and total CMS-frame energy of FSR photons not matched to the tag and not from the signal side.\n"
                 "- ccbarTagNPhotosOut, ccbarTagEPhotosOut: same for PHOTOS photons.\n"
                 "- ccbarTagAllMotherPDG: PDG code of the allMother.");

  setPropertyFlags(c_ParallelProcessingCertified);

  addParam("listName", m_listName, "Name of the input ParticleList.");
  addParam("looseMCMatching", m_looseMatching, "Perform loose mc matching", false);
  addParam("ccbarTagMatching", m_ccbarTagMatching, "Perform ccbar tag matching", false);
}


void MCMatcherParticlesModule::initialize()
{
  // check that there are MCParticles: shout if not
  if (!m_mcparticles.isValid()) {
    B2WARNING("No MCParticles array found!"
              << " This is obvously fine if you're analysing real data,"
              << " but you have added the MCMatcher module to your path,"
              << " did you mean to do this?");
    return;
  }

  // if we have MCParticles then continue with the initialisation
  m_particles.isRequired();
  m_particles.registerRelationTo(m_mcparticles);
  m_plist.isRequired(m_listName);

  bool legacyAlgorithm = AnalysisConfiguration::instance()->useLegacyMCMatching();
  B2INFO("MCMatcher module will search for Particle -> MCParticle associations for the ParticleList " << m_listName << ".");
  if (legacyAlgorithm)
    B2INFO(" - The MCMatcher will use legacy algorithm suitable for analysis of Belle MC.");
  else
    B2INFO("  - The MCMatcher will use default algorithm suitable for analysis of Belle II MC.");
}


void MCMatcherParticlesModule::event()
{
  // if no MCParticles then silently skip
  if (!m_mcparticles.isValid())
    return;
  if (!m_plist) {
    B2ERROR("ParticleList " << m_listName << " not found");
    return;
  }

  if (m_ccbarTagMatching) {
    m_labToCms = PCmsLabTransform().rotateLabToCms();
    m_nISR = 0;
    m_eISR = 0;
    // get Z0, virtual photon
    m_allMother = nullptr;
    for (int j = 0; j < m_mcparticles.getEntries(); j++) {
      const MCParticle* mc = m_mcparticles[j];
      if (!m_allMother && isAllMotherPDG(mc->getPDG())) m_allMother = mc;
      if (mc->hasStatus(MCParticle::c_IsISRPhoton)) {
        ++m_nISR;
        m_eISR += (m_labToCms * mc->get4Vector()).E();
      }
    }
    if (!m_allMother) B2FATAL("MCMatcherParticlesModule; tag matching - event has no AllMother?");
  }

  const unsigned int n = m_plist->getListSize();
  for (unsigned i = 0; i < n; i++) {
    const Particle* part = m_plist->getParticle(i);

    MCMatching::setMCTruth(part);

    if (m_looseMatching)
      setLooseMCMatch(part);

    if (m_ccbarTagMatching)
      setCCbarTagMatch(part);
  }
}

void MCMatcherParticlesModule::setLooseMCMatch(const Particle* particle)
{
  if (particle->hasExtraInfo("looseMCMotherPDG")) // nothing to do; already set
    return;

  // get all FS daughters
  vector<const Particle*> fsDaughters = particle->getFinalStateDaughters();

  // map for counting how many times given mcparticle is mother of daughters
  CounterMap motherCount;

  for (auto daughter : fsDaughters) {
    const MCParticle* mcDaughter = daughter->getRelatedTo<MCParticle>();
    if (!mcDaughter)
      continue;

    vector<int> genMothers;
    MCMatching::fillGenMothers(mcDaughter, genMothers);

    for (auto motherIndex : genMothers) {
      // exclude ROOT particles: Upsilon(nS), virtual photon
      int motherPDG =  m_mcparticles[motherIndex - 1]->getPDG();
      if ((motherPDG == 553) ||
          (motherPDG == 100553) ||
          (motherPDG == 200553) ||
          (motherPDG == 300553) ||
          (motherPDG == 9000553) ||
          (motherPDG == 9010553) ||
          (motherPDG == 10022))
        continue;

      motherCount[motherIndex]++;
    }
  }

  // find first most common mother
  auto commonMother = std::max_element
                      (
                        motherCount.begin(), motherCount.end(),
  [](std::pair <unsigned int, unsigned int> p1, std::pair <unsigned int, unsigned int> p2) {
    bool returnValue = false;
    if (p1.second < p2.second)
      returnValue = true;
    else if (p1.second == p2.second)
      returnValue = p2.first > p1.first;

    return returnValue;
  }
                      );

  // No common mother found, all daughters have no associated MC Particle
  if (commonMother == motherCount.end()) {
    Particle* thisParticle = m_particles[particle->getArrayIndex()];
    thisParticle->addExtraInfo("looseMCMotherPDG",   -1);
    thisParticle->addExtraInfo("looseMCMotherIndex", -1);
    thisParticle->addExtraInfo("looseMCWrongDaughterN", -1);
    thisParticle->addExtraInfo("looseMCWrongDaughterPDG", -1);
    thisParticle->addExtraInfo("looseMCWrongDaughterBiB", -1);
    return;
  }

  const MCParticle* mcMother = m_mcparticles[commonMother->first - 1];

  Particle* thisParticle = m_particles[particle->getArrayIndex()];
  thisParticle->addExtraInfo("looseMCMotherPDG",   mcMother->getPDG());
  thisParticle->addExtraInfo("looseMCMotherIndex", mcMother->getArrayIndex());
  thisParticle->addExtraInfo("looseMCWrongDaughterN", fsDaughters.size() - commonMother->second);

  // find out what kind of particle was wrongly added
  // only for the case where there is only one such particle
  // This is the most interesting case. If two or more
  // particles are wrongly added, then a candidate looks
  // like background
  int wrongParticlePDG = 0; // PDG code of the wrongly matched particle
  int wrongParticleBiB = 0; // true (false) if particle doesn't (does) have MCParticle relation
  if (fsDaughters.size() - commonMother->second == 1) {
    for (auto daughter : fsDaughters) {
      const MCParticle* mcDaughter = daughter->getRelatedTo<MCParticle>();
      if (!mcDaughter) {
        wrongParticlePDG  = daughter->getPDGCode();
        wrongParticleBiB = 1;
      }

      vector<int> genMothers;
      MCMatching::fillGenMothers(mcDaughter, genMothers);

      // check if current daughter descends from common mother
      if (find(genMothers.begin(), genMothers.end(), commonMother->first) != genMothers.end())
        continue;

      // daughter is not a child of common mother
      wrongParticlePDG = daughter->getPDGCode();
    }
  }

  thisParticle->addExtraInfo("looseMCWrongDaughterPDG", wrongParticlePDG);
  thisParticle->addExtraInfo("looseMCWrongDaughterBiB", wrongParticleBiB);

}


int MCMatcherParticlesModule::ccbarTagPartialHelper( // used to remove correct fsps in the tag, and check which MC particles are left out
  const MCParticle* mcParticle,
  std::vector<const MCParticle*>& fspMC,
  std::vector<const MCParticle*>& missedParticles
)
{
  bool caughtAll = true;
  bool missedAll = true;
  for (auto& mcDaughter : mcParticle->getDaughters()) {
    auto it = std::find(fspMC.begin(), fspMC.end(), mcDaughter);
    if (it != fspMC.end()) {
      fspMC.erase(it);
      missedAll = false;
    } else {
      if (!mcDaughter->hasStatus(MCParticle::c_PrimaryParticle)) {
        std::vector<const MCParticle*> notCounted; // Geant4 secondaries are never "missed"; look inside them only to find matched FSPs.
        if (ccbarTagPartialHelper(mcDaughter, fspMC, notCounted) != 0) missedAll = false;
        continue;
      }
      int mcDaugPDG = std::abs(mcDaughter->getPDG());
      // Belle MC legacy remnants
      if (mcDaugPDG == 21) continue; // ignore gluons
      else if (mcDaugPDG >= 1 && mcDaugPDG <= 6) continue; // ignore quarks
      else if (mcDaughter->getNDaughters() == 0) { // TODO any other particles that should be ignored, due to Belle MC generation?
        missedParticles.push_back(mcDaughter);
        caughtAll = false;
      } else {
        std::vector<const MCParticle*> tempMissedParticles;
        int status = ccbarTagPartialHelper(mcDaughter, fspMC, tempMissedParticles);
        if (status == 0) {
          missedParticles.push_back(mcDaughter);
          caughtAll = false;
        } else if (status == 1) {
          missedAll = false; // tempMissedParticles is empty
        } else {
          missedAll = false;
          caughtAll = false;
          missedParticles.insert(missedParticles.end(), tempMissedParticles.begin(), tempMissedParticles.end());
        }
      }
    }

  }

  if (missedAll) return 0;
  else if (caughtAll) return 1;
  else return 2;
}


int MCMatcherParticlesModule::ccbarTagPartialHelper( // used to find unabsorbed signal MC particles
  const MCParticle* mcParticle,
  const std::vector<const MCParticle*>& fspMC,
  int* sigAbsN, double* sigAbsE
)
{
  bool caughtAll = true;
  bool missedAll = true;
  for (auto& mcDaughter : mcParticle->getDaughters()) {
    auto it = std::find(fspMC.begin(), fspMC.end(), mcDaughter);
    if (it != fspMC.end()) {
      missedAll = false;
      if (sigAbsN != nullptr) *sigAbsN += 1;
      if (sigAbsE != nullptr) *sigAbsE += (m_labToCms * mcDaughter->get4Vector()).E();
    } else if (mcDaughter->hasStatus(MCParticle::c_IsFSRPhoton) || mcDaughter->hasStatus(MCParticle::c_IsPHOTOSPhoton)) {
      continue;   // radiation from the signal: neither absorbed nor "missed"
    } else if (!mcDaughter->hasStatus(MCParticle::c_PrimaryParticle)) {
      if (ccbarTagPartialHelper(mcDaughter, fspMC, sigAbsN, sigAbsE) != 0) missedAll = false;   // secondary: transparent
    } else if (mcDaughter->getNDaughters() == 0) caughtAll = false;
    else {
      int status = ccbarTagPartialHelper(mcDaughter, fspMC, sigAbsN, sigAbsE);
      if (status == 0) caughtAll = false;
      else if (status == 1) missedAll = false;
      else {
        missedAll = false;
        caughtAll = false;
      }
    }
  }
  if (missedAll) return 0;
  else if (caughtAll) return 1;
  else return 2;
}


void MCMatcherParticlesModule::setCCbarTagMatch(const Particle* particle)
{
  if (particle->hasExtraInfo("ccbarTagSignalStatus")) // nothing to do; already set
    return;
  int ccbarTagSignal = 0;
  Particle* thisParticle = m_particles[particle->getArrayIndex()];

  thisParticle->addExtraInfo("ccbarTagAllMotherPDG", m_allMother->getPDG());
  thisParticle->addExtraInfo("ccbarTagAllMotherMass", m_allMother->getMass());
  thisParticle->addExtraInfo("ccbarTagNISR", m_nISR);
  thisParticle->addExtraInfo("ccbarTagEISR", m_eISR);

  int sigPDGCode = particle->getPDGCode() * (-1); // get info about signal particles
  // MC match of every tag final-state particle, looked up once (nullptr if unmatched)
  std::vector<const MCParticle*> tagMC;
  for (const Particle* fsp : particle->getFinalStateDaughters())
    tagMC.push_back(fsp->getMCParticle());

  int eventStatus = 0;                 // 0: no signal particle in the event
  double bestAbsE = 0, bestAbsFrac = std::numeric_limits<double>::infinity();
  int bestAbsN = 0;
  const MCParticle* signalMCParticle = nullptr;
  for (int i = 0; i < m_mcparticles.getEntries(); i++) {
    const MCParticle* mc = m_mcparticles[i];
    if (mc->getPDG() == sigPDGCode) {
      int sigAbsN = 0;
      double sigAbsE = 0;
      const int recStatus = ccbarTagPartialHelper(mc, tagMC, &sigAbsN, &sigAbsE);
      const double eCMS = (m_labToCms * mc->get4Vector()).E();
      if (recStatus == 0) {
        eventStatus = 1;
        signalMCParticle = mc;
        bestAbsN = 0; bestAbsE = 0; bestAbsFrac = 0;
        break;
      } else if (recStatus == 2) {
        if (eventStatus != 2) bestAbsFrac = std::numeric_limits<double>::infinity();  // drop status-3 values
        eventStatus = 2; // otherwise: partially absorbed by the tag
        const double absFrac = sigAbsE / std::max<double>(eCMS, 1e-9);
        if (absFrac < bestAbsFrac) {
          bestAbsE = sigAbsE;
          bestAbsN = sigAbsN;
          bestAbsFrac = absFrac;
          signalMCParticle = mc;
        }
      } else if (eventStatus == 0) {
        eventStatus = 3; // otherwise: fully absorbed by the tag
        bestAbsE = sigAbsE;
        bestAbsN = sigAbsN;
        bestAbsFrac = sigAbsE / std::max<double>(eCMS, 1e-9);
        signalMCParticle = mc;
      }
    }
  }
  if (eventStatus == 0) bestAbsFrac = 0;
  thisParticle->addExtraInfo("ccbarTagSignalStatus", eventStatus);
  ccbarTagSignal += eventStatus;
  thisParticle->addExtraInfo("ccbarTagSigAbsN", bestAbsN);
  thisParticle->addExtraInfo("ccbarTagSigAbsE", bestAbsE);
  thisParticle->addExtraInfo("ccbarTagSigAbsFrac", bestAbsFrac);

  // recursive TagMCpdg, Nleft particles ---------------------------------
  std::vector<const MCParticle*> fspLeft = tagMC;
  std::vector<const MCParticle*> missedParticles;
  ccbarTagPartialHelper(m_allMother, fspLeft, missedParticles);
  bool foundCharm = false;
  for (auto* mcpart : missedParticles) {
    if (isOpenCharm(mcpart->getPDG())) {
      foundCharm = true;
      thisParticle->addExtraInfo("ccbarTagMCpdg", mcpart->getPDG());
      const MCParticle* mcpartMother = mcpart->getMother();
      int mcpartMotherPDG = 0;
      if (mcpartMother) mcpartMotherPDG = mcpartMother->getPDG();
      thisParticle->addExtraInfo("ccbarTagMCpdgMother", mcpartMotherPDG);
      break;
    }
  }
  if (!foundCharm) {
    thisParticle->addExtraInfo("ccbarTagMCpdg", 0);
    thisParticle->addExtraInfo("ccbarTagMCpdgMother", 0);
  }

  // Missed particles that are the signal particle itself, or descend from it, are expected to be missed.
  auto isSignalSide = [signalMCParticle](const MCParticle * p) {
    if (!signalMCParticle) return false;
    for (const MCParticle* a = p; a; a = a->getMother())                // signal or descendant
      if (a == signalMCParticle) return true;
    for (const MCParticle* a = signalMCParticle->getMother(); a; a = a->getMother())  // ancestor
      if (a == p) return true;
    return false;
  };
  std::vector<const MCParticle*> leftParticles;
  int nFSROut = 0, nPhotosOut = 0;
  double eFSROut = 0, ePhotosOut = 0;
  for (const MCParticle* p : missedParticles) {
    if (isSignalSide(p)) continue;
    const bool isFSR = p->hasStatus(MCParticle::c_IsFSRPhoton);
    const bool isPhotos = p->hasStatus(MCParticle::c_IsPHOTOSPhoton);
    const double eCMS = (m_labToCms * p->get4Vector()).E();
    if (isFSR)    { ++nFSROut;    eFSROut    += eCMS; }
    if (isPhotos) { ++nPhotosOut; ePhotosOut += eCMS; }
    if (isFSR || isPhotos) continue;   // counted above, not in Nleft
    leftParticles.push_back(p);
  }
  thisParticle->addExtraInfo("ccbarTagNFSROut", nFSROut);
  thisParticle->addExtraInfo("ccbarTagEFSROut", eFSROut);
  thisParticle->addExtraInfo("ccbarTagNPhotosOut", nPhotosOut);
  thisParticle->addExtraInfo("ccbarTagEPhotosOut", ePhotosOut);

  thisParticle->addExtraInfo("ccbarTagNextraFSP", fspLeft.size());
  ccbarTagSignal += 10 * std::min<int>(fspLeft.size(), 9);
  thisParticle->addExtraInfo("ccbarTagNleft", leftParticles.size());
  ccbarTagSignal += 100 * (int)leftParticles.size();
  thisParticle->addExtraInfo("ccbarTagSignal", ccbarTagSignal);

  const MCParticle* first  = nullptr;
  const MCParticle* second = nullptr;
  int nLeftSignal = 0, nLeftNu = 0, nLeftNeutral = 0, nLeftGamma = 0, nLeftOther = 0;
  for (const MCParticle* p : leftParticles) {
    if (!p) continue;
    const int apdg = std::abs(p->getPDG());
    if (p->getPDG() == sigPDGCode) ++nLeftSignal;
    else if (apdg == 12 || apdg == 14 || apdg == 16) ++nLeftNu;
    else if (apdg == 130 || apdg == 2112) ++nLeftNeutral;   // K_L, neutron / antineutron
    else if (apdg == 22) ++nLeftGamma;
    else ++nLeftOther;

    if (!first || p->getMass() > first->getMass()) {
      second = first;
      first  = p;
    } else if (!second || p->getMass() > second->getMass()) {
      second = p;
    }
  }
  thisParticle->addExtraInfo("ccbarTagNleft1stPDG", first ? first->getPDG() : 0);
  thisParticle->addExtraInfo("ccbarTagNleft2ndPDG", second ? second->getPDG() : 0);
  thisParticle->addExtraInfo("ccbarTagNleftSignal", nLeftSignal);
  thisParticle->addExtraInfo("ccbarTagNleftNu", nLeftNu);
  thisParticle->addExtraInfo("ccbarTagNleftNeutral", nLeftNeutral);
  thisParticle->addExtraInfo("ccbarTagNleftGamma", nLeftGamma);
  thisParticle->addExtraInfo("ccbarTagNleftOther", nLeftOther);

  // daughter and allmother checks
  int nWOmcParticles = 0;
  int nWOmother = 0;
  int nNonCommonAllMother = 0;
  for (const auto* daughter : particle->getDaughters()) {
    const MCParticle* mc = daughter->getMCParticle();
    if (!mc && daughter->hasExtraInfo("ccbarTagNwoMC")) {
      nWOmcParticles      += daughter->getExtraInfo("ccbarTagNwoMC");
      nWOmother           += daughter->getExtraInfo("ccbarTagNwoMCMother");
      nNonCommonAllMother += daughter->getExtraInfo("ccbarTagNnoAllMother");
      continue;
    }
    if (!mc) { nWOmcParticles++; continue; }
    if (!mc->getMother()) { nWOmother++; continue; }
    const MCParticle* root = mc;
    while (root->getMother()) root = root->getMother();
    if (root != m_allMother) nNonCommonAllMother++;
  }
  thisParticle->addExtraInfo("ccbarTagNwoMC", nWOmcParticles);
  thisParticle->addExtraInfo("ccbarTagNwoMCMother", nWOmother);
  thisParticle->addExtraInfo("ccbarTagNnoAllMother", nNonCommonAllMother);

  // daughter mcErrors ---------------------------------
  int nHasMissingGamma = 0;
  int nHasMissingNeutrino = 0;
  int nHasDecayInFlight = 0;
  int nHasSevereMCError = 0;
  int nMissRecoDaughters = 0;
  for (const auto* daughter : particle->getDaughters()) { // TODO think about less strict conditions
    if (daughter->hasExtraInfo("ccbarTagNmissRecoDaughters")) {
      nHasMissingGamma    += daughter->getExtraInfo("ccbarTagNmissGamma");
      nHasMissingNeutrino += daughter->getExtraInfo("ccbarTagNmissNeutrino");
      nHasDecayInFlight   += daughter->getExtraInfo("ccbarTagNdecayInFlight");
      nHasSevereMCError   += daughter->getExtraInfo("ccbarTagNsevereMCError");
      nMissRecoDaughters  += daughter->getExtraInfo("ccbarTagNmissRecoDaughters");
      continue;
    }

    const int mcError = MCMatching::getMCErrors(daughter, daughter->getMCParticle());
    const int flags = mcError & ~MCMatching::c_MissingResonance;   // missing resonance is benign
    if (flags == 0) continue;
    nMissRecoDaughters += 1;
    const int gammaBits = MCMatching::c_MissGamma | MCMatching::c_MissFSR | MCMatching::c_MissPHOTOS;
    const int knownBits = gammaBits | MCMatching::c_MissNeutrino | MCMatching::c_DecayInFlight;
    if (flags & gammaBits)                   nHasMissingGamma += 1;
    if (flags & MCMatching::c_MissNeutrino)  nHasMissingNeutrino += 1;
    if (flags & MCMatching::c_DecayInFlight) nHasDecayInFlight += 1;
    if (flags & ~knownBits)                  nHasSevereMCError += 1;   // MisID, AddedWrongParticle, ...
  }
  thisParticle->addExtraInfo("ccbarTagNmissGamma", nHasMissingGamma);
  thisParticle->addExtraInfo("ccbarTagNmissNeutrino", nHasMissingNeutrino);
  thisParticle->addExtraInfo("ccbarTagNdecayInFlight", nHasDecayInFlight);
  thisParticle->addExtraInfo("ccbarTagNsevereMCError", nHasSevereMCError);
  thisParticle->addExtraInfo("ccbarTagNmissRecoDaughters", nMissRecoDaughters);
}
