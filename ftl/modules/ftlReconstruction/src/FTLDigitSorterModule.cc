/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#include <ftl/modules/ftlReconstruction/FTLDigitSorterModule.h>
#include <framework/datastore/StoreArray.h>
#include <framework/datastore/RelationArray.h>
#include <framework/logging/Logger.h>
#include <vxd/geometry/GeoCache.h>

#include <mdst/dataobjects/MCParticle.h>
#include <ftl/dataobjects/FTLTrueHit.h>
#include <ftl/reconstruction/Pixel.h>

#include <algorithm>
#include <vector>


using namespace std;
using namespace Belle2;
using namespace Belle2::FTL;
using namespace boost::python;


//-----------------------------------------------------------------
//                 Register the Module
//-----------------------------------------------------------------
REG_MODULE(FTLDigitSorter);

//-----------------------------------------------------------------
//                 Implementation
//-----------------------------------------------------------------

FTLDigitSorterModule::FTLDigitSorterModule() : Module()
{
  //Set module properties
  setDescription("This module sorts the existing FTLDigits collection and also "
                 "updates the corresponding Relation to MCParticles and TrueHits. This is "
                 "needed for unsorted pixel data as the Clusterizer expects sorted input.");
  setPropertyFlags(c_ParallelProcessingCertified);
  addParam("merge", m_mergeDuplicates,
           "If true, merge digits on the same pixel that are closer in time than doubleHitResolution "
           "(charges added up to the ADC saturation, earlier time kept), otherwise keep only the first one", true);
  addParam("doubleHitResolution", m_doubleHitResolution,
           "Minimum time in ns between two digits on one pixel to keep them as separate hits. "
           "With 0 (default) all digits with a time are kept and the pile-up is left to the clustering. "
           "Keep it equal to the DoubleHitResolution of the FTLDigitizer.", 0.0);
  addParam("trimDigits", m_trimDigits, "If true, pixel data will be checked to detect malformed pixels. Such pixels will be scarded.",
           true);
  addParam("digits", m_storeDigitsName, "FTLDigit collection name", string(""));
  addParam("truehits", m_storeTrueHitsName, "FTLTrueHit collection name", string(""));
  addParam("particles", m_storeMCParticlesName, "MCParticle collection name", string(""));
  addParam("digitsToTrueHits", m_relDigitTrueHitName, "Digits to TrueHit relation name",
           string(""));
  addParam("digitsToMCParticles", m_relDigitMCParticleName, "Digits to MCParticles relation name",
           string(""));
}

void FTLDigitSorterModule::initialize()
{
  //Register collections
  StoreArray<FTLDigit> storeDigits(m_storeDigitsName);
  StoreArray<MCParticle> storeMCParticles(m_storeMCParticlesName);
  StoreArray<FTLTrueHit> storeTrueHits(m_storeTrueHitsName);
  storeDigits.isRequired();
  storeMCParticles.isOptional();
  storeTrueHits.isOptional();

  RelationArray relDigitMCParticles(storeDigits, storeMCParticles, m_relDigitMCParticleName);
  RelationArray relDigitTrueHits(storeDigits, storeTrueHits, m_relDigitTrueHitName);
  relDigitMCParticles.isOptional();
  relDigitTrueHits.isOptional();

  m_storeDigitsName = storeDigits.getName();
  m_storeTrueHitsName = storeTrueHits.getName();
  m_storeMCParticlesName = storeMCParticles.getName();

  m_relDigitTrueHitName = relDigitTrueHits.getName();
  m_relDigitMCParticleName = relDigitMCParticles.getName();
}

void FTLDigitSorterModule::event()
{
  StoreArray<FTLDigit> storeDigits(m_storeDigitsName);
  // If not digits, nothing to do
  if (!storeDigits || !storeDigits.getEntries()) return;

  const VXD::GeoCache& geo = VXD::GeoCache::getInstance();

  RelationArray relDigitMCParticle(m_relDigitMCParticleName);
  RelationArray relDigitTrueHit(m_relDigitTrueHitName);

  //List of mappings from old indices to new indices
  std::vector<RelationArray::consolidation_type> relationIndices(storeDigits.getEntries());
  //Pixel information per sensor, to sort according to row, column and time
  std::map<VxdID, std::vector<Pixel>> sensors;

  // Fill sensor information to get sorted FTLDigit indices
  const int nPixels = storeDigits.getEntries();
  for (int i = 0; i < nPixels; i++) {
    const FTLDigit* const storeDigit = storeDigits[i];
    VxdID sensorID = storeDigit->getSensorID();
    if (!geo.validSensorID(sensorID)) {
      B2DEBUG(20, "Malformed FTLDigit, VxdID $" << hex << sensorID.getID() << ", dropping. (" << sensorID << ")");
      continue;
    }

    const SensorInfo& info = dynamic_cast<const SensorInfo&>(VXD::GeoCache::getInstance().getSensorInfo(
                                                               sensorID));

    // TODO Apply masking of bad channels
    //if (  FTLPixelMasker::getInstance().pixelOK(storeDigit->getSensorID(), storeDigit->getUCellID(), storeDigit->getVCellID())  ) {
    if (true) {
      // Trim digits
      if (!m_trimDigits || goodDigit(storeDigit, info)) {
        sensors[sensorID].emplace_back(storeDigit, i);
      } else {
        B2DEBUG(20, "Encountered a malformed digit in FTLDigit sorter: " << endl
                << "VxdID: " << sensorID.getLayerNumber() << "/"
                << sensorID.getLadderNumber() << "/"
                << sensorID.getSensorNumber() << " u = " << storeDigit->getUCellID() << "v = " << storeDigit->getVCellID()
                << " DISCARDED.");
      }
    }
  }

  // Now we loop over sensors and reorder the digits list
  // To do this, we create a copy of the existing digits
  m_digitcopy.clear();
  m_digitcopy.insert(end(m_digitcopy), begin(storeDigits), end(storeDigits));
  // and a vector to remember which index changed into what
  unsigned int index(0);
  // And just loop over the sensors and assign the digits at the correct position
  for (auto& sensor : sensors) {
    std::vector<Pixel>& pixels = sensor.second;
    // Order by row and column, and in time within one pixel. Digits without time sort last.
    std::stable_sort(pixels.begin(), pixels.end(), [](const Pixel & a, const Pixel & b) {
      return a < b || (a == b && a.getTime() < b.getTime());
    });

    const SensorInfo& info = dynamic_cast<const SensorInfo&>(geo.getSensorInfo(sensor.first));
    // Saturation of the readout: a piled-up hit cannot exceed the ADC range
    const double maxCharge = info.getApplyBinaryReadout() ? 1.0 : static_cast<double>(info.getMaxADUCode());

    const FTL::Pixel* lastpx = nullptr;
    // Time of the latest digit merged into the current one, the pile-up window is counted from it
    float lastTime = FTLDigit::c_noTime;
    for (const FTL::Pixel& px : pixels) {
      const bool sameAddress = lastpx && px == *lastpx;
      // Two digits on the same pixel are separate hits if the second one arrives at least the
      // double-hit resolution after the previous one. Digits without time cannot be resolved.
      const bool resolved = FTLDigit::isTimed(px.getTime()) && px.getTime() - lastTime >= m_doubleHitResolution;
      if (!sameAddress || resolved) {
        //Overwrite the digit
        *storeDigits[index] = m_digitcopy[px.getIndex()];
        //Remember old and new index
        relationIndices[px.getIndex()] = std::make_pair(index, false);
        //increment next index
        ++index;
        lastTime = px.getTime();
      } else {
        //The front-end cannot resolve this digit from the previous one on the same pixel (pile-up):
        //merge or drop it
        if (m_mergeDuplicates) {
          //Merge the two pixels. As the FTLDigit does not have setters we have to create a new object.
          //The charges add up to the ADC saturation and the hit keeps the earlier leading edge.
          const FTLDigit& old = *storeDigits[index - 1];
          const FTLDigit& pileUp = m_digitcopy[px.getIndex()];
          *storeDigits[index - 1] = FTLDigit(old.getSensorID(), old.getUCellID(), old.getVCellID(),
                                             std::min(double(old.getCharge()) + pileUp.getCharge(), maxCharge),
                                             std::min(old.getTime(), pileUp.getTime()));
          relationIndices[px.getIndex()] = std::make_pair(index - 1, false);
          if (FTLDigit::isTimed(px.getTime())) lastTime = px.getTime();
        } else {
          //Otherwise delete the second pixel by omitting it here and removing relation elements on consolidation
          relationIndices[px.getIndex()] = std::make_pair(0, true);
        }
      }
      lastpx = &px;
    }
  }
  //Resize if we omitted/merged one or more elements
  storeDigits.getPtr()->ExpandCreate(index);

  // Finally we just need to reorder the RelationArrays and delete elements
  // referencing pixels which were ignored because that adress was set more
  // than once
  RelationArray::ReplaceVec<> from(relationIndices);
  RelationArray::Identity to;
  if (relDigitMCParticle) relDigitMCParticle.consolidate(from, to, RelationArray::c_deleteElement);
  if (relDigitTrueHit) relDigitTrueHit.consolidate(from, to, RelationArray::c_deleteElement);
}
