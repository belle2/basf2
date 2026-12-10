/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * Forked from https://github.com/iLCSoft/MarlinKinfit                    *
 *                                                                        *
 * Further information about the fit engine and the user interface        *
 * provided in MarlinKinfit can be found at                               *
 * https://www.desy.de/~blist/kinfit/doc/html/                            *
 * and in the LCNotes LC-TOOL-2009-001 and LC-TOOL-2009-004 available     *
 * from http://www-flc.desy.de/lcnotes/                                   *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#ifndef __MOMENTUMCONSTRAINT_H
#define __MOMENTUMCONSTRAINT_H

#include "analysis/OrcaKinFit/ParticleConstraint.h"

namespace Belle2 {

  namespace OrcaKinFit {

    class ParticleFitObject;

//  Class PConstraint:
/// Implements a constraint of the form efact*sum(E)+pxfact*sum(px)+pyfact*sum(py)+pzfact*sum(pz)=value
    /**
     *
     * Author: Jenny List, Benno List
     * Last update: $Date: 2008/02/18 09:59:34 $
     *          by: $Author: blist $
     *
     */
    class MomentumConstraint : public ParticleConstraint {
    public:
      /// Constructor
      explicit MomentumConstraint(double efact_ = 0,     ///< Factor for energy sum
                                  double pxfact_ = 0,   ///< Factor for px sum
                                  double pyfact_ = 0,   ///< Factor for py sum
                                  double pzfact_ = 0,   ///< Factor for pz sum
                                  double value_ = 0     ///< Target value of sum
                                 );
      virtual ~MomentumConstraint() override;
      virtual double getValue() const override;
      /// Get first order derivatives.
      /// Call this with a predefined array "der" with the necessary number of entries!
      virtual void getDerivatives(int idim,      ///< First dimension of the array
                                  double der[]   ///< Array of derivatives, at least idim x idim
                                 ) const override;

      // not used at all
      //    virtual void addToGlobalDerMatrix (double lambda, int idim, double *M) const;

      virtual void invalidateCache() const override;

      /// Returns the basis of the intermediate variables (see BaseDefs) in which the derivatives are given
      virtual int getVarBasis() const override;

    protected:
      /// Updates the cached number of free parameters
      void updateCache() const;


      double efact;   ///< Factor for energy sum
      double pxfact;  ///< Factor for px sum
      double pyfact;  ///< Factor for py sum
      double pzfact;  ///< Factor for pz sum
      double value;   ///< Target value of sum

      mutable bool cachevalid; ///< Whether the cached number of free parameters is valid
      mutable int  nparams;    ///< Cached number of free parameters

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

#endif // __MOMENTUMCONSTRAINT_H
