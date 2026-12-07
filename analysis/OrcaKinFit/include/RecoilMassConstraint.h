/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#ifndef __RECOILMASSCONSTRAINT_H
#define __RECOILMASSCONSTRAINT_H

#include "analysis/OrcaKinFit/ParticleConstraint.h"

namespace Belle2 {
  namespace OrcaKinFit {

    class ParticleFitObject;

    /// Implements a constraint on the mass recoiling against the fit objects, for a given beam four-momentum
    class RecoilMassConstraint : public ParticleConstraint {
    public:

      /// Constructor
      explicit RecoilMassConstraint(double recoilmass = 0., double beampx = 0., double beampy = 0., double beampz = 0,
                                    double beampe = 0.);

      /// Virtual destructor
      virtual ~RecoilMassConstraint() override;

      /// Returns the value of the constraint
      virtual double getValue() const override;

      /// Get first order derivatives.
      /// Call this with a predefined array "der" with the necessary number of entries!
      virtual void getDerivatives(int idim,      ///< First dimension of the array
                                  double der[]   ///< Array of derivatives, at least idim x idim
                                 ) const override;

      /// Get the actual recoil mass of the fit objects
      virtual double getRecoilMass();

      /// Sets the target recoil mass of the constraint
      virtual void setRecoilMass(double recoilmass);

      /// Returns the basis of the intermediate variables (see BaseDefs) in which the derivatives are given
      virtual int getVarBasis() const override;

    protected:

      double m_recoilMass; ///< Target recoil mass
      double m_beamPx;     ///< px of the beam
      double m_beamPy;     ///< py of the beam
      double m_beamPz;     ///< pz of the beam
      double m_beamE;      ///< Energy of the beam

      /// Second derivatives with respect to the 4-vectors of Fit objects i and j; result false if all derivatives are zero
      virtual bool secondDerivatives(int i,                         ///< number of 1st FitObject
                                     int j,                        ///< number of 2nd FitObject
                                     double* derivatives           ///< The result 4x4 matrix
                                    ) const override;

      /// First derivatives with respect to the 4-vector of Fit objects i; result false if all derivatives are zero
      virtual bool firstDerivatives(int i,                         ///< number of 1st FitObject
                                    double* derivatives           ///< The result 4-vector
                                   ) const override;

      enum { VAR_BASIS = 0 }; // this means that the constraint knows about E,px,py,pz

    };

  }// end OrcaKinFit namespace
} // end Belle2 namespace

#endif // __RECOILMASSCONSTRAINT_H
