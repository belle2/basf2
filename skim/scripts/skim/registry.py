# !/usr/bin/env python3

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

from importlib import import_module
import pandas as pd

from basf2 import B2ERROR

from tabulate import tabulate


_RegisteredSkims = [
    # --- Flagged skims ---
    ("70000000", "flagged", "f_custom"),  # flag for running custom skim combinations
    ("71000100", "flagged", "f_SLME_p1"),
    ("71000200", "flagged", "f_SLME_p2"),
    ("71000300", "flagged", "f_SLME_p3"),
    ("71000400", "flagged", "f_SLME_p4"),
    ("72000100", "flagged", "f_EWP_p1"),
    ("72000200", "flagged", "f_EWP_p2"),
    ("72000300", "flagged", "f_EWP_p3"),
    ("72000400", "flagged", "f_EWP_p4"),
    ("73000100", "flagged", "f_TDCPV_p1"),
    ("73000200", "flagged", "f_TDCPV_p2"),
    ("73000300", "flagged", "f_TDCPV_p3"),
    ("73000400", "flagged", "f_TDCPV_p4"),
    ("74000100", "flagged", "f_bhadronic_p1"),  # btocharmless is included here
    ("74000200", "flagged", "f_bhadronic_p2"),  # btocharmless is included here
    ("74000300", "flagged", "f_bhadronic_p3"),  # btocharmless is included here
    ("74000400", "flagged", "f_bhadronic_p4"),  # btocharmless is included here
    ("75000100", "flagged", "f_quarkonium_p1"),
    ("75000200", "flagged", "f_quarkonium_p2"),
    ("75000300", "flagged", "f_quarkonium_p3"),
    ("75000400", "flagged", "f_quarkonium_p4"),
    ("77000100", "flagged", "f_charm_p1"),
    ("77000200", "flagged", "f_charm_p2"),
    ("77000300", "flagged", "f_charm_p3"),
    ("77000400", "flagged", "f_charm_p4"),
    ("78000100", "flagged", "f_dark_p1"),
    ("78000200", "flagged", "f_dark_p2"),
    ("78000300", "flagged", "f_dark_p3"),
    ("78000400", "flagged", "f_dark_p4"),
    ("79000100", "flagged", "f_tau_p1"),
    ("79000200", "flagged", "f_tau_p2"),
    ("79000300", "flagged", "f_tau_p3"),
    ("79000400", "flagged", "f_tau_p4"),
    ("71000101", "flagged", "f_SLME_p1_v2"),  # v2 - fold in off-campaign skims into flagged for rel9
    ("71000201", "flagged", "f_SLME_p2_v2"),
    ("71000301", "flagged", "f_SLME_p3_v2"),
    ("71000401", "flagged", "f_SLME_p4_v2"),
    ("72000101", "flagged", "f_EWP_p1_v2"),
    ("72000201", "flagged", "f_EWP_p2_v2"),
    ("72000301", "flagged", "f_EWP_p3_v2"),
    ("72000401", "flagged", "f_EWP_p4_v2"),
    ("73000101", "flagged", "f_TDCPV_p1_v2"),
    ("73000201", "flagged", "f_TDCPV_p2_v2"),
    ("73000301", "flagged", "f_TDCPV_p3_v2"),
    ("73000401", "flagged", "f_TDCPV_p4_v2"),
    ("74000101", "flagged", "f_bhadronic_p1_v2"),  # btocharmless is included here
    ("74000201", "flagged", "f_bhadronic_p2_v2"),  # btocharmless is included here
    ("74000301", "flagged", "f_bhadronic_p3_v2"),  # btocharmless is included here
    ("74000401", "flagged", "f_bhadronic_p4_v2"),  # btocharmless is included here
    ("75000101", "flagged", "f_quarkonium_p1_v2"),
    ("75000201", "flagged", "f_quarkonium_p2_v2"),
    ("75000301", "flagged", "f_quarkonium_p3_v2"),
    ("75000401", "flagged", "f_quarkonium_p4_v2"),
    ("77000101", "flagged", "f_charm_p1_v2"),
    ("77000201", "flagged", "f_charm_p2_v2"),
    ("77000301", "flagged", "f_charm_p3_v2"),
    ("77000401", "flagged", "f_charm_p4_v2"),
    ("78000101", "flagged", "f_dark_p1_v2"),
    ("78000201", "flagged", "f_dark_p2_v2"),
    ("78000301", "flagged", "f_dark_p3_v2"),
    ("78000401", "flagged", "f_dark_p4_v2"),
    ("79000101", "flagged", "f_tau_p1_v2"),
    ("79000201", "flagged", "f_tau_p2_v2"),
    ("79000301", "flagged", "f_tau_p3_v2"),
    ("79000401", "flagged", "f_tau_p4_v2"),

    # --- WG0: Systematics ---
    ("10000000", "systematics", "Random"),
    ("10600100", "systematics", "Systematics_invalid"),  # renamed to SystematicsDstar.
    ("10600300", "systematics", "SystematicsTracking"),
    ("10600400", "systematics", "Resonance"),
    ("10600500", "systematics", "SystematicsRadMuMu"),
    ("10600600", "systematics", "SystematicsEELL"),
    ("10600700", "systematics", "SystematicsRadEE"),
    ("10600800", "systematics", "SystematicsFourLeptonFromHLTFlag"),
    ("10600900", "systematics", "SystematicsRadMuMuFromHLTFlag"),
    ("10601200", "systematics", "SystematicsBhabha"),
    ("10601300", "systematics", "SystematicsCombinedHadronic"),
    ("10601400", "systematics", "SystematicsCombinedLowMulti_invalid"),  # Previous version of 10601401 w/o SystematicPhiGamma
    ("10601401", "systematics", "SystematicsCombinedLowMulti"),
    ("10601500", "systematics", "SystematicsDstar"),
    ("10611000", "systematics", "SystematicsJpsi"),
    ("10611100", "systematics", "SystematicsKshort"),
    ("10620200", "systematics", "SystematicsLambda"),
    ("11640100", "systematics", "SystematicsPhiGamma"),

    # --- WG1: SL + missing energy ---
    ("11110100", "semileptonic", "PRsemileptonicUntagged"),
    ("11130300", "leptonic", "LeptonicUntagged"),
    ("11130301", "leptonic", "dilepton_invalid"),  # transferred to TDCPV WG skim file. New skim code: 13130300
    ("11160200", "semileptonic", "SLUntagged_invalid"),  # pre-PromptRel9
    ("11160202", "semileptonic", "SLUntagged"),  # succeeds 11160200
    ("11160201", "semileptonic", "B0toDstarl_Kpi_Kpipi0_Kpipipi"),
    ("11170100", "semileptonic", "BtoDl_and_ROE_e_or_mu_or_lowmult"),
    ("11180100", "fei", "feiHadronicB0"),
    ("11180200", "fei", "feiHadronicBplus"),
    ("11180300", "fei", "feiSLB0"),
    ("11180301", "fei", "feiSLB0_RDstar"),
    ("11180400", "fei", "feiSLBplus"),
    ("11180500", "fei", "feiHadronic"),
    ("11180501", "fei", "feiHadronic_DstEllNu"),
    ("11180600", "fei", "feiSL"),

    # --- WG2: Electroweak penguins ---
    ("12120400", "ewp", "B0TwoBody"),
    ("12120500", "ewp", "FourLepton"),
    ("12120600", "ewp", "RadiativeDilepton"),
    ("12160100", "ewp", "BtoXgamma"),
    ("12160200", "ewp", "BtoXll"),
    ("12160300", "ewp", "BtoXll_LFV"),
    ("12160400", "ewp", "inclusiveBplusToKplusNuNu_invalid"),  # deprecated skim

    # --- WG3: Time-dependent CP violation ---
    ("13110100", "tdcpv", "TDCPV_inclusiveJpsi"),
    ("13130300", "tdcpv", "TDCPV_dilepton"),
    ("13160200", "tdcpv", "TDCPV_ccs_invalid"),  # deprecated
    ("13160201", "tdcpv", "TDCPV_ccs"),  # 13160200 --> 13160201
    ("13160300", "tdcpv", "TDCPV_qqs_invalid"),  # deprecated
    ("13160301", "tdcpv", "TDCPV_qqs"),  # 13160300 --> 13160301
    ("13160400", "tdcpv", "TDCPV_klong_invalid"),  # deprecated
    ("13160401", "tdcpv", "TDCPV_klong"),  # 13160400 --> 13160401

    # --- WG4: Charmed B decays ---
    ("14120300", "btocharm", "BtoD0h_Kspi0"),
    ("14120400", "btocharm", "BtoD0h_Kspipipi0"),
    # B0 -> D-(k+ ""- pi-)pi+
    ("14140500", "btocharm", "BtoD0h_Kspi0pi0_invalid"),  # deprecated
    # Add when skim script is ready
    ("14161400", "btocharm", "BtoDstarpipipi0_D0pi_Kpi_invalid"),  # deprecated
    ("14161401", "btocharm", "BtoDstarpipipi0_D0pi_Kpi"),  # added after light-2609-luna
    ("14120600", "btocharm", "B0toDpi_Kpipi"),
    ("14120602", "btocharm", "B0toDpi_KpipiLooseDelE"),
    ("14120601", "btocharm", "B0toDpi_Kspi"),   # B0 -> D-(Ks pi-)pi+
    ("14120603", "btocharm", "B0toDh_Kpipi"),   # B0 -> D-(K+ pi- pi-) h+, h=pi, K
    # B0 -> D*-(anti-D0 pi-)pi+    With anti-D0 -> k+ pi-
    ("14120700", "btocharm", "B0toDstarPi_D0pi_Kpi"),
    # merge  B0 -> D*-(anti-D0 pi-)pi+ with anti-D0 -> k- pi+ pi+ pi-
    # and anti-D0 -> K- pi+ pi0
    ("14120800", "btocharm", "B0toDstarPi_D0pi_Kpipipi_Kpipi0_invalid"),  # deprecated
    ("14120801", "btocharm", "B0toDstarPi_D0pi_Kpipipi_Kpipi0"),  # added after light-2609-luna
    ("14121100", "btocharm", "B0toDrho_Kpipi"),
    ("14121101", "btocharm", "B0toDrho_Kspi"),
    ("14121200", "btocharm", "B0toDstarRho_D0pi_Kpi"),
    ("14121201", "btocharm", "B0toDstarRho_D0pi_Kpipipi_Kpipi0_invalid"),  # deprecated
    ("14121202", "btocharm", "B0toDstarRho_D0pi_Kpipipi_Kpipi0"),  # added after light-2609-luna
    ("14121600", "btocharm", "BptoD0etapi_Kpi"),
    ("14121601", "btocharm", "BptoD0pipi0_Kpi"),
    ("14140100", "btocharm", "BtoD0h_hh"),
    ("14140101", "btocharm", "BtoD0h_Kpi"),
    ("14121400", "btocharm", "B0toDstarpipi0_D0pi_Kpi"),
    # B+ -> anti-D0/anti-D0* (K- pi+ pi+ pi-, K- ""+ pi0) h+
    ("14140102", "btocharm", "BtoD0h_Kpipipi_Kpipi0"),
    ("14121500", "btocharm", "B0toDstaretapi_D0pi_Kpi"),
    ("14140200", "btocharm", "BtoD0h_Kshh"),
    ("14141000", "btocharm", "BtoD0rho_Kpi"),
    ("14141001", "btocharm", "BtoD0rho_Kpipipi_Kpipi0_invalid"),
    ("14141002", "btocharm", "B0toDD_Kpipi_Kspi"),
    ("14141003", "btocharm", "B0toDstarD"),
    ("14121300", "btocharm", "B0toD0Kpipi0_pi0"),
    ("14160200", "btocharm", "B0toDs1D_invalid"),  # deprecated
    ("14160202", "btocharm", "B0toDs1D"),  # added after light-2609-luna
    ("14160201", "btocharm", "B0toDDs0star"),
    ("14141701", "btocharm", "B0toDomegapi_Kpipi_pipipi0_invalid"),  # deprecated
    ("14141704", "btocharm", "B0toDomegapi_Kpipi_pipipi0"),  # added after light-2609-luna
    ("14141702", "btocharm", "B0toDomegapi_Kspi_pipipi0_invalid"),  # deprecated
    ("14141705", "btocharm", "B0toDomegapi_Kspi_pipipi0"),  # added after light-2609-luna
    ("14141703", "btocharm", "BtoD0pi_Kpiomega_pipipi0_invalid"),  # deprecated
    ("14141706", "btocharm", "BtoD0pi_Kpiomega_pipipi0"),  # added after light-2609-luna
    ("14141805", "btocharm", "antiB0toDstar0pipi_Kpi"),
    ("14121401", "btocharm", "BtoDstpipi_D0pi_Kpi"),
    ("14121402", "btocharm", "BtoDpipi_Kpipi"),
    ("14121403", "btocharm", "BtoDsDsst_Kpi_KK"),
    ("14123300", "btocharm", "antiB0toDpipi0_Kpipi"),
    ("14163400", "btocharm", "antiB0toDsDsst_Kpi0"),
    ("14121404", "btocharm", "antiB0toDstpipi0_Kpi"),

    # --- WG5: Quarkonium ---
    ("15410300", "quarkonium", "InclusiveLambda"),
    ("15420100", "quarkonium", "BottomoniumEtabExclusive"),
    ("15440100", "quarkonium", "BottomoniumUpsilon"),
    ("15460400", "quarkonium", "InclusiveUpsilon"),
    ("15460600", "quarkonium", "InclusiveUpsilonLoose"),
    ("16460100", "quarkonium", "ISRpipicc_invalid"),  # Subset of 16460200, deleted.
    ("16460200", "quarkonium", "CharmoniumPsi"),

    # --- WG7: Charm physics ---
    ("17230100", "charm", "XToD0_D0ToHpJm"),  # D0 -> K pi/pi pi/K K
    # D0 -> K pi/pi pi/K K
    ("17230200", "charm", "XToD0_D0ToNeutrals"),
    ("17230300", "charm", "DstToD0Pi_D0ToRare"),  # D0 -> g g/e e/mu mu
    ("17230400", "charm", "XToDp_DpToKsHp"),  # D+ -> Ks h+
    ("17230500", "charm", "XToDp_DpToHpHmJp"),  # D+ -> h+ h- j+
    ("17230600", "charm", "LambdacTopHpJm"),  # Lambda_c+ -> proton h+ j-
    # ("17230700", "charm", "DstToD0Pi_D0ToGeneric_invalid"), #D* -> D0 -> generic decays, pre-PromptRel9
    ("17230701", "charm", "DstToD0Pi_D0ToGeneric"),  # D* -> D0 -> generic decays
    # Charmed baryons
    ("17230900", "charm", "LambdacToSHpJm"),  # Lambda_c+ -> Sigma+ h+ j-
    ("17231000", "charm", "XicpTopHpJm"),  # Xi_c+ -> proton h+ j-
    ("17231100", "charm", "XicToXimPipPim"),  # Xi_c+ -> Sigma+/Xi h+ j- (k+)
    ("17231200", "charm", "Xic0ToLHpJm"),  # Xi_c0 -> Lambda0 h+ j-
    ("17231300", "charm", "XicpToLKsHp"),  # Xi_c+ -> Lambda Ks h+, Xi- pi+ h+
    # D* -> D0
    ("17240100", "charm", "DstToD0Pi_D0ToHpJm_invalid"),  # deprecated
    ("17240101", "charm", "DstToD0Pi_D0ToHpJm"),  # 17240100 --> 17240101 in PromptRel9
    # D* -> D0 -> K/pi- pi/pi+ pi0 (RS+WS)
    ("17240200", "charm", "DstToD0Pi_D0ToHpJmPi0"),  # D* -> D0 -> h h pi0
    # D* -> D0 -> Ks omega / Ks eta -> Ks pi+ pi- pi0
    ("17240400", "charm", "DstToD0Pi_D0ToKsOmega"),
    # D* -> D0 -> K- pi+ eta (""+WS)
    ("17240500", "charm", "DstToD0Pi_D0ToHpJmEta"),
    # D* -> D0 -> pi0 pi0/Ks pi0/Ks Ks
    ("17240600", "charm", "DstToD0Pi_D0ToNeutrals"),
    ("17240700", "charm", "DstToD0Pi_D0ToHpJmKs"),  # D* -> D0 -> h h Ks
    # D* -> D0 -> K- pi+ pi0 (""+WS)
    ("17240800", "charm", "EarlyData_DstToD0Pi_D0ToHpJmPi0"),
    ("17240900", "charm", "EarlyData_DstToD0Pi_D0ToHpHmPi0"),  # D* -> D0 -> h h pi0
    ("17241000", "charm", "DstToDpPi0_DpToHpPi0"),  # D*+ -> D+ pi0, D+ -> h+ pi0
    ("17232000", "charm", "DpToHpPi0"),  # D+ -> h+ pi0
    ("17241100", "charm", "DstToD0Pi_D0ToHpHmHpJm"),  # D* -> D0 -> h h h j
    ("17241200", "charm", "DstToD0Pi_D0ToVGamma"),  # D* -> D0 -> vgamma
    ("17220100", "charm", "DpToPipEpEm"),  # D+ -> pi+ e+ e-
    ("17220200", "charm", "DpToPipMupMum"),  # D+ -> pi+ mu+ mu-
    ("17220300", "charm", "DpToPipKpKm"),  # D+ -> pi+ K+ K-
    ("17260100", "charm", "DpToHpOmega"),  # D+ -> K/pi+ omega / omega -> pi+ pi- pi0
    ("17260200", "charm", "DspToHpOmega"),  # D_s+ -> K/pi+ omega / omega -> pi+ pi- pi0
    ("17241300", "charm", "DpToEtaHp"),  # D+ -> eta h+
    ("17241400", "charm", "LambdacToGeneric"),  # Lambda_c+ -> X
    ("17241500", "charm", "DstToD0Pi_D0ToEtaEta"),  # D* -> D0 -> eta eta
    ("17231400", "charm", "XcpToHmellpellp"),  # charm hadron -> LNV

    # --- WG8: Dark matter searches and tau physics ---
    ("18000000", "dark", "InelasticDarkMatter"),
    ("18000001", "dark", "RadBhabhaV0Control"),
    ("18020100", "dark", "SinglePhotonDark"),
    ("18020200", "dark", "GammaGammaControlKLMDark"),
    ("18020300", "dark", "ALP3Gamma"),
    ("18020400", "dark", "EGammaControlDark"),
    ("18020500", "dark", "InelasticDarkMatterWithDarkHiggs"),
    ("18020600", "dark", "DimuonPlusVisibleDarkHiggs"),
    ("18020700", "dark", "DielectronPlusVisibleDarkHiggs"),
    ("18020800", "dark", "BtoK_ALP2Gamma"),
    ("18020900", "dark", "TopologicalDarkPion"),
    ("18022400", "dark", "DimuonRecoilMassSquared"),
    ("18022500", "dark", "DarkShower"),
    ("18130100", "dark", "BtoKplusLLP"),
    ("18360100", "taupair", "TauLFV"),
    ("18370100", "dark", "AA2uuuu"),
    ("18520100", "dark", "DimuonPlusMissingEnergy"),
    ("18520200", "dark", "ElectronMuonPlusMissingEnergy"),
    ("18520300", "dark", "DielectronPlusMissingEnergy"),
    ("18520400", "dark", "LFVZpVisible_invalid"),  # pre-PromptRel9
    ("18520401", "dark", "LFVZpVisible"),  # PromptRel9
    ("18520600", "dark", "ZpVisible"),
    ("18520500", "lowMulti", "LowMassTwoTrack"),
    ("18530100", "lowMulti", "TwoTrackLeptonsForLuminosity"),
    ("18530200", "lowMulti", "SingleTagPseudoScalar"),
    ("18530600", "lowMulti", "LowMassOneTrack"),
    ("18530700", "lowMulti", "PNbarHad"),
    ("18530800", "lowMulti", "TauTauTauTau"),  # PromptRel9
    ("18570600", "taupair", "TauGeneric"),
    ("18570700", "taupair", "TauThrust"),
    ("18570800", "taupair", "TauKshort"),
    ("18570900", "taupair", "TauToMuMuMu"),

    # --- WG9: Charmless B decays ---
    ("19120100", "btocharmless", "BtoPi0Pi0_invalid"),  # deprecated
    ("19120101", "btocharmless", "BtoPi0Pi0"),  # added after light-2609-luna
    ("19120400", "btocharmless", "BtoRhopRhom_invalid"),
    ("19120401", "btocharmless", "BtoRhopRhom_invalid2"),
    ("19120402", "btocharmless", "BtoRhopRhom"),  # added after light-2609-luna
    ("19130201", "btocharmless", "BtoHadTracks"),
    ("19130300", "btocharmless", "BtoHad1Pi0"),
    ("19130310", "btocharmless", "BtoHad3Tracks1Pi0"),
    ("19130600", "btocharmless", "BtoPi0Eta_invalid"),  # deprecated
    ("19130601", "btocharmless", "BtoPi0Eta"),  # added after light-2609-luna
    ("19140100", "btocharmless", "BtoEtaRhop"),
    ("19140200", "btocharmless", "BtoEtapRhop"),
    ("19140300", "btocharmless", "BtoEtaOmega_invalid"),
    ("19140301", "btocharmless", "BtoEtaOmega"),
    ("19140400", "btocharmless", "BtoEtapOmega"),
    ("19140500", "btocharmless", "BtoEtapKstp"),
]
"""
A list of all official registered skims and their skim code and parent module. Entries
must be of the form ``(code, module, name)``.
"""


def _add_skim_registry_table(SkimRegistry):
    """
    Decorator to add a Sphinx table to the docstring of the skim registry.

    Inserts table wherever '<TABLE>' is in the docstring.
    """

    df = pd.DataFrame(_RegisteredSkims, columns=["Skim code", "Module", "Skim name"])
    df = df[["Module", "Skim name", "Skim code"]].sort_values(by=["Module", "Skim code"])
    table = tabulate(df, showindex="never", tablefmt="grid", headers=df.columns)

    # Manual text manipulation (read: filthy hack) to make the table hierarchical
    OriginalLines = table.split("\n")
    header, OriginalLines, footer = OriginalLines[:2], OriginalLines[2:-1], OriginalLines[-1]
    CurrentModule = ""
    lines = []
    lines.append("\n    ".join(header))
    for BorderLine, TextLine in zip(OriginalLines[::2], OriginalLines[1::2]):
        segments = TextLine.split("|")
        module = segments[1].lstrip().rstrip()
        if CurrentModule == module:
            segments[1] = " " * len(segments[1])
            BorderLine = "|" + " " * len(segments[1]) + BorderLine.lstrip("+").lstrip("-")
        else:
            CurrentModule = module
        lines.append(BorderLine)
        lines.append("|".join(segments))
    lines.append(footer)

    SkimRegistry.__doc__ = SkimRegistry.__doc__.replace("<TABLE>", "\n    ".join(lines))

    return SkimRegistry


@_add_skim_registry_table
class SkimRegistryClass:
    """
    Class containing information on all official registered skims. This class also
    contains helper functions for getting information from the registry. For
    convenience, an instance of this class is provided: `skim.registry.Registry`.

    The table below lists all registered skims and their skim codes:

    <TABLE>
    """
    _registry = _RegisteredSkims

    def __init__(self):
        self._codes = [code for code, _, _ in self._registry]
        self._modules = list({module for _, module, _ in self._registry})
        self._names = [names for _, _, names in self._registry]

    @property
    def names(self):
        """A list of all registered skim names."""
        return self._names

    @property
    def codes(self):
        """A list of all registered skim codes."""
        return self._codes

    @property
    def modules(self):
        """A list of all registered skim modules."""
        return self._modules

    def get_skim_module(self, SkimName):
        """Retrieve the skim module name from the registry which contains the given
        skim.

        Parameters:
            SkimName (str): Name of the skim as it appears in the skim registry.

        Returns:
            The name of the skim module which contains the skim.
        """
        lookup = {name: module for _, module, name in self._registry}
        try:
            return lookup[SkimName]
        except KeyError:
            B2ERROR(
                f"Unrecognised skim name {SkimName}. "
                "Please add your skim to the list in `skim/scripts/skim/registry.py`."
            )
            raise LookupError(SkimName)

    def get_skims_in_module(self, SkimModule):
        """Retrieve a list of the skims listed in the registry as existing in
        the given skim module.

        Parameters:
            SkimModule (str): The name of the module, *e.g.* ``btocharmless`` (not
                ``skim.btocharmless`` or ``btocharmless.py``).

        Returns:
            The skims listed in the registry as belonging to ``SkimModule``.
        """
        if SkimModule not in self.modules:
            B2ERROR(f"Unrecognised skim module {SkimModule}.")
            raise LookupError(SkimModule)

        ModuleLookup = {name: module for _, module, name in self._registry}
        NameLookup = {
            module: [name for name in self.names if ModuleLookup[name] == module]
            for module in self.modules
        }
        return NameLookup[SkimModule]

    def get_skim_function(self, SkimName):
        """Get the skim class constructor for the given skim.

        This is achieved by importing the module listed alongside the skim name in the
        skim registry.

        Parameters:
            SkimName (str): Name of the skim to be found.

        Returns:
            The class constructor for the given skim.
        """
        ModuleName = self.get_skim_module(SkimName)
        SkimModule = import_module(f"skim.WGs.{ModuleName}")
        return getattr(SkimModule, SkimName)

    def encode_skim_name(self, SkimName):
        """Find the 8 digit skim code assigned to the skim with the provided name.

        Parameters:
            SkimName (str): Name of the corresponding skim as it appears in the skim registry.

        Returns:
            8 digit skim code assigned to the given skim.
        """
        lookup = {name: code for code, _, name in self._registry}
        try:
            return lookup[SkimName]
        except KeyError:
            B2ERROR(
                f"Unrecognised skim name {SkimName}. "
                "Please add your skim to the list in `skim/scripts/skim/registry.py`."
            )
            raise LookupError(SkimName)

    def decode_skim_code(self, SkimCode):
        """Find the name of the skim which corresponds to the provided skim code.

        This is useful to determine the skim script used to produce a specific uDST
        file, given the 8-digit code name of the file itself.

        Parameters:
            SkimCode (str): 8 digit skim code assigned to some skim.

        Returns:
            Name of the corresponding skim as it appears in the skim registry.
        """
        lookup = {code: name for code, _, name in self._registry}
        try:
            return lookup[SkimCode]
        except KeyError:
            B2ERROR(
                f"Unrecognised skim code {SkimCode}. "
                "Please add your skim to the list in `skim/scripts/skim/registry.py`."
            )
            raise LookupError(SkimCode)


Registry = SkimRegistryClass()
"""
An instance of `skim.registry.SkimRegistryClass`. Use this in your script to get
information from the registry.

    >>> from skim.registry import Registry
    >>> Registry.encode_skim_name("SinglePhotonDark")
    18020100
"""
