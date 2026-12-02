/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

/* Own header. */
#include <analysis/modules/LowEnergyPi0IdentificationExpert/LowEnergyPi0IdentificationExpertModule.h>

/* Analysis headers. */
#include <analysis/variables/ECLVariables.h>

/* Basf2 headers. */
#include <mva/dataobjects/DatabaseRepresentationOfWeightfile.h>
#include <mva/interface/Interface.h>

using namespace Belle2;

REG_MODULE(LowEnergyPi0IdentificationExpert);

LowEnergyPi0IdentificationExpertModule::LowEnergyPi0IdentificationExpertModule(): Module()
{
  setDescription("Low-energy pi0 identification.");
  addParam("Pi0ListName", m_Pi0ListName, "Pi0 particle list name.",
           std::string("pi0"));
  addParam("identifier", m_identifier,
           "Database identifier or file used to load the weights.",
           m_identifier);
  setPropertyFlags(c_ParallelProcessingCertified);
}

LowEnergyPi0IdentificationExpertModule::~LowEnergyPi0IdentificationExpertModule()
{
}

void LowEnergyPi0IdentificationExpertModule::initialize()
{
  m_ListPi0.isRequired(m_Pi0ListName);
  if (not(m_identifier.ends_with(".root") or m_identifier.ends_with(".xml"))) {
    m_weightfile_representation = std::unique_ptr<DBObjPtr<DatabaseRepresentationOfWeightfile>>(new
                                  DBObjPtr<DatabaseRepresentationOfWeightfile>(m_identifier));
  }
  MVA::AbstractInterface::initSupportedInterfaces();
}

void LowEnergyPi0IdentificationExpertModule::terminate()
{
  m_expert.reset();
  m_dataset.reset();
}

void LowEnergyPi0IdentificationExpertModule::beginRun()
{
  if (m_weightfile_representation) {
    if (m_weightfile_representation->hasChanged()) {
      std::stringstream ss((*m_weightfile_representation)->m_data);
      auto weightfile = MVA::Weightfile::loadFromStream(ss);
      init_mva(weightfile);
    }
  } else {
    auto weightfile = MVA::Weightfile::loadFromFile(m_identifier);
    init_mva(weightfile);
  }
}


void LowEnergyPi0IdentificationExpertModule::init_mva(MVA::Weightfile& weightfile)
{
  const auto& supported_interfaces = MVA::AbstractInterface::getSupportedInterfaces();
  MVA::GeneralOptions generalOptions;
  weightfile.getOptions(generalOptions);
  weightfile.addSignalFraction(0.5);
  m_expert = supported_interfaces.at(generalOptions.m_method)->getExpert();
  m_expert->load(weightfile);
  std::vector<float> dummy;
  dummy.resize(generalOptions.m_variables.size(), 0);
  m_dataset = std::unique_ptr<MVA::SingleDataset>(new MVA::SingleDataset(generalOptions, std::move(dummy), 0));
  for (size_t i = 0; i < generalOptions.m_variables.size(); ++i) {
    if (generalOptions.m_variables[i] == "pi0.gammaLowEnergy.zernikeMVA") {
      m_hasZernikeMVA = true;
    }
    if (generalOptions.m_variables[i] ==
        "pi0.gammaLowEnergy.beamBackgroundSuppression") {
      m_hasBeamBackgroundSuppression = true;
    }
  }
}

void LowEnergyPi0IdentificationExpertModule::checkExtraInfo(
  const Particle* pi0, const Particle* gamma) const
{
  if (!pi0->hasExtraInfo("lowEnergyPi0VetoGammaLowEnergy") ||
      !pi0->hasExtraInfo("lowEnergyPi0VetoGammaHighEnergy")) {
    B2FATAL("Low-energy pi0 veto extra info is not available. "
            "Please use LowEnergyPi0VetoExpertModule to create it. "
            "The module is loaded by lowEnergyPi0Identification().");
  }
  if (!gamma->hasExtraInfo("beamBackgroundSuppression")) {
    B2FATAL("Beam-background suppression extra info is not available. "
            "Please apply getBeamBackgroundProbability() to the gamma list.");
  }
  if (!gamma->hasExtraInfo("fakePhotonSuppression")) {
    B2FATAL("Fake-photon suppression exatra info is not available. "
            "Please apply getFakePhotonProbability() to the gamma list.");
  }
}

void LowEnergyPi0IdentificationExpertModule::event()
{
  int n = m_ListPi0->getListSize();
  for (int i = 0; i < n; ++i) {
    Particle* pi0 = m_ListPi0->getParticle(i);
    const Particle* gamma1 = pi0->getDaughter(0);
    const Particle* gamma2 = pi0->getDaughter(1);
    const Particle* gammaLowEnergy, *gammaHighEnergy;
    checkExtraInfo(pi0, gamma1);
    if (gamma1->getEnergy() > gamma2->getEnergy()) {
      gammaLowEnergy = gamma2;
      gammaHighEnergy = gamma1;
    } else {
      gammaLowEnergy = gamma1;
      gammaHighEnergy = gamma2;
    }
    m_dataset->m_input[0] =
      pi0->getExtraInfo("lowEnergyPi0VetoGammaLowEnergy");
    m_dataset->m_input[1] =
      pi0->getExtraInfo("lowEnergyPi0VetoGammaHighEnergy");
    m_dataset->m_input[2] = Variable::eclClusterE9E21(gammaLowEnergy);
    m_dataset->m_input[3] = Variable::eclClusterE9E21(gammaHighEnergy);
    m_dataset->m_input[4] = Variable::eclClusterTheta(gammaLowEnergy);
    m_dataset->m_input[5] = Variable::eclClusterTheta(gammaHighEnergy);
    int index = 6;
    if (m_hasBeamBackgroundSuppression) {
      m_dataset->m_input[index] =
        gammaLowEnergy->getExtraInfo("beamBackgroundSuppression");
      index++;
      m_dataset->m_input[index] =
        gammaHighEnergy->getExtraInfo("beamBackgroundSuppression");
      index++;
      m_dataset->m_input[index] =
        gammaLowEnergy->getExtraInfo("fakePhotonSuppression");
      index++;
      m_dataset->m_input[index] =
        gammaHighEnergy->getExtraInfo("fakePhotonSuppression");
      index++;
    }
    if (m_hasZernikeMVA) {
      m_dataset->m_input[index] =
        Variable::eclClusterZernikeMVA(gammaLowEnergy);
      index++;
      m_dataset->m_input[index] =
        Variable::eclClusterZernikeMVA(gammaHighEnergy);
      index++;
      double gammaLowEnergyIsolation =
        Variable::eclClusterIsolation(gammaLowEnergy);
      if (std::isnan(gammaLowEnergyIsolation))
        gammaLowEnergyIsolation = -1;
      m_dataset->m_input[index] = gammaLowEnergyIsolation;
      double gammaHighEnergyIsolation =
        Variable::eclClusterIsolation(gammaHighEnergy);
      if (std::isnan(gammaHighEnergyIsolation))
        gammaHighEnergyIsolation = -1;
      index++;
      m_dataset->m_input[index] = gammaHighEnergyIsolation;
    }
    float identification = m_expert->apply(*m_dataset)[0];
    pi0->addExtraInfo("lowEnergyPi0Identification", identification);
  }
}
