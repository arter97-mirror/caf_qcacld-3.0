/*
 * Copyright (c) 2021, The Linux Foundation. All rights reserved.
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.

 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

/**
 * DOC : lim_mlo.c
 *
 * WLAN Host Device Driver file for 802.11be (Extremely High Throughput)
 * support.
 *
 */

#include "lim_mlo.h"
#include "sch_api.h"
#include "lim_types.h"
#include "wlan_mlo_mgr_ap.h"
#include "wlan_mlo_mgr_op.h"
#include <wlan_mlo_mgr_peer.h>
#include <lim_assoc_utils.h>
#include <wlan_mlo_mgr_peer.h>
#include <lim_utils.h>
#include <utils_mlo.h>
#include "wlan_action_oui_api.h"
#include "wlan_mlo_mgr_sta.h"

#ifdef WLAN_FEATURE_11BN_ECU
/**
 * lim_get_ecu_info_from_rnr() - extract ECU info from an RNR TBTT entry
 * @data: pointer to the start of the TBTT information field
 * @tbtt_len: TBTT Information Length from the neighbor AP info header
 * @ebpcc_cnt: output — set to the EBPCC value when ECU type is recognised
 *
 * Reads the ECU Parameters subfield and writes the Enhanced BSS Parameter
 * Change Count to @ebpcc_cnt when critical_update_type equals
 * ECU_TYPE_UHR_PARAM_UPDATE. Unrecognised types are silently dropped.
 *
 * Return: void
 */
static void lim_get_ecu_info_from_rnr(const uint8_t *data,
				      uint8_t tbtt_len,
				      uint8_t *ebpcc_cnt)
{
	uint8_t raw_ecu_byte;
	struct lim_ecu_info ecu_info;

	if (!data || !ebpcc_cnt)
		return;

	if (tbtt_len < TBTT_NEIGHBOR_AP_BSSID_S_SSID_BSS_PARAM_20MHZ_PSD_MLD_PARAM_ECU)
		return;

	raw_ecu_byte = data[TBTT_NEIGHBOR_AP_BSSID_S_SSID_BSS_PARAM_20MHZ_PSD_MLD_PARAM];
	ecu_info.enhanced_bss_param_change_cnt = QDF_GET_BITS(
						raw_ecu_byte,
						ECU_EBPCC_BIT_POS,
						ECU_EBPCC_BIT_WIDTH);
	ecu_info.critical_update_type = QDF_GET_BITS(
						raw_ecu_byte,
						ECU_CU_TYPE_BIT_POS,
						ECU_CU_TYPE_BIT_WIDTH);
	ecu_info.enhanced_all_updates_included = QDF_GET_BITS(
						raw_ecu_byte,
						ECU_ALL_UPDATES_BIT_POS,
						ECU_ALL_UPDATES_BIT_WIDTH);
	ecu_info.valid = false;

	if (ecu_info.critical_update_type == ECU_TYPE_UHR_PARAM_UPDATE) {
		*ebpcc_cnt = ecu_info.enhanced_bss_param_change_cnt;
		ecu_info.valid = true;
		pe_debug("ECU info from RNR: ebpcc=%d, type=%d, all_updates=%d",
			 *ebpcc_cnt, ecu_info.critical_update_type,
			 ecu_info.enhanced_all_updates_included);
	} else if (ecu_info.critical_update_type != 0) {
		pe_debug("Unrecognized ECU type=%d in RNR, ignoring",
			 ecu_info.critical_update_type);
	}
}
#else
static void lim_get_ecu_info_from_rnr(const uint8_t *data,
				      uint8_t tbtt_len,
				      uint8_t *ebpcc_cnt)
{
}
#endif /* WLAN_FEATURE_11BN_ECU */

QDF_STATUS lim_get_partner_link_info_from_rnr(const uint8_t *rnr,
					      uint8_t linkid, uint8_t *bpcc,
					      uint8_t *opclass, uint8_t *chan,
					      uint8_t *ebpcc_cnt)

{
	const uint8_t *data, *rnr_end;
	struct neighbor_ap_info_field *neighbor_ap_info;
	uint8_t tbtt_type, tbtt_len, tbtt_count;
	uint8_t mld_pos, mld_id, link_id;
	struct rnr_mld_info *mld_param;
	int32_t i, len;
	uint8_t nbr_ap_info_len = sizeof(struct neighbor_ap_info_field);

	if (!rnr)
		return QDF_STATUS_E_INVAL;

	if (ebpcc_cnt)
		*ebpcc_cnt = 0;

	rnr_end = rnr + rnr[TAG_LEN_POS] + MIN_IE_LEN;
	data = rnr + PAYLOAD_START_POS;
	while ((data + sizeof(struct neighbor_ap_info_field)) <= rnr_end) {
		neighbor_ap_info = (struct neighbor_ap_info_field *)data;
		*opclass = neighbor_ap_info->operating_class;
		*chan = neighbor_ap_info->channel_number;
		tbtt_count = neighbor_ap_info->tbtt_header.tbtt_info_count;
		tbtt_len = neighbor_ap_info->tbtt_header.tbtt_info_length;
		tbtt_type = neighbor_ap_info->tbtt_header.tbbt_info_fieldtype;
		len = tbtt_len * (tbtt_count + 1) + nbr_ap_info_len;
		if (data + len > rnr_end) {
			pe_debug("error about rnr length");
			return QDF_STATUS_E_INVAL;
		}

		if (tbtt_len >=
		    TBTT_NEIGHBOR_AP_BSSID_S_SSID_BSS_PARAM_20MHZ_PSD_MLD_PARAM)
			mld_pos =
			      TBTT_NEIGHBOR_AP_BSSID_S_SSID_BSS_PARAM_20MHZ_PSD;
		else
			mld_pos = 0;

		if (mld_pos == 0 || tbtt_type != 0) {
			data += len;
			continue;
		}

		data += nbr_ap_info_len;
		for (i = 0; i < tbtt_count + 1; i++) {
			mld_param = (struct rnr_mld_info *)&data[mld_pos];
			mld_id = mld_param->mld_id;
			if (mld_id == 0) {
				link_id = mld_param->link_id;
				if (linkid == link_id) {
					*bpcc = mld_param->bss_param_change_cnt;
					pe_debug("rnr bpcc %d, chan %d, opclass %d, linkid %d",
						 *bpcc, *chan, *opclass,
						 linkid);
					lim_get_ecu_info_from_rnr(
						data, tbtt_len, ebpcc_cnt);
					return QDF_STATUS_SUCCESS;
				}
			}
			data += tbtt_len;
		}
	}

	return QDF_STATUS_E_INVAL;
}

QDF_STATUS lim_get_bpcc_from_mlo_ie(tSchBeaconStruct *bcn, uint8_t *bpcc)
{
	struct sir_multi_link_ie *mlo_ie;
	QDF_STATUS status = QDF_STATUS_E_INVAL;

	if (!bcn)
		return status;

	mlo_ie = &bcn->mlo_ie;
	if (mlo_ie->mlo_ie_present &&
	    mlo_ie->mlo_ie.bss_param_change_cnt_present) {
		*bpcc = mlo_ie->mlo_ie.bss_param_change_count;
		pe_debug("mlie bpcc %d", *bpcc);
		status = QDF_STATUS_SUCCESS;
	} else {
		*bpcc = 0;
	}

	return status;
}

bool lim_check_cu_happens(struct wlan_objmgr_vdev *vdev,
			  uint8_t link_id, uint8_t new_bpcc)
{
	uint8_t bpcc;
	QDF_STATUS status;

	if (!vdev || !wlan_vdev_mlme_is_mlo_vdev(vdev))
		return false;

	status = wlan_mlo_get_cu_bpcc(vdev, link_id, &bpcc);
	if (QDF_IS_STATUS_ERROR(status))
		return false;

	/*
	 * If old and new BPCC are non-zero and if new BPCC is greater than
	 * old BPCC then treat it as CU and process the rest of the beacon
	 * contents. If the new and old BPCC are zero, then ignore the CU
	 * processing.
	 */
	if (!new_bpcc && !bpcc)
		return false;

	pe_debug_rl("link id %d new bpcc %d, old bpcc %d",
		    link_id, new_bpcc, bpcc);

	if (new_bpcc && new_bpcc < bpcc)
		return false;

	wlan_mlo_set_cu_bpcc(vdev, link_id, new_bpcc);

	return true;
}

#ifdef WLAN_FEATURE_11BN_ECU
bool lim_check_ecu_happens(struct wlan_objmgr_vdev *vdev,
			   uint8_t link_id, uint8_t new_ebpcc)
{
	uint8_t ebpcc;
	QDF_STATUS status;

	if (!vdev || !wlan_vdev_mlme_is_mlo_vdev(vdev))
		return false;

	status = mlo_get_ecu_ebpcc(vdev, link_id, &ebpcc);
	if (QDF_IS_STATUS_ERROR(status))
		return false;

	pe_debug_rl("vdev_id %d link_id %d new_ebpcc %d old_ebpcc %d",
		    wlan_vdev_get_id(vdev), link_id, new_ebpcc, ebpcc);

	if (new_ebpcc == ebpcc)
		return false;

	return true;
}

/**
 * lim_parse_uhr_mode_dps() - Parse DPS Operation Parameters from a UHR
 *                            Parameter Update IE mode tuple
 * @mode_params: pointer to the raw mode parameter bytes for this tuple
 * @mode_length: number of valid bytes at @mode_params
 * @dps: output structure to populate with parsed DPS parameters
 *
 * Parses the 4-octet DPS Operation Parameters field carried in a DPS mode
 * tuple of the UHR Parameter Update IE into @dps.  Field offsets follow
 * the WLAN_UHR_DPS_* constants defined in wlan_cmn_ieee80211.h which track
 * IEEE P802.11bn/D1.4 Table 9-ccc (DPS Operation Parameters field format),
 * p. 428.
 *
 * Return: QDF_STATUS_SUCCESS on success, QDF_STATUS_E_INVAL if @mode_params
 * or @dps is NULL, or if @mode_length is less than WLAN_UHR_DPS_OP_PARAM_LEN.
 */
static QDF_STATUS lim_parse_uhr_mode_dps(uint8_t *mode_params,
					 uint8_t mode_length,
					 struct wlan_uhr_dps_op_params *dps)
{
	uint32_t raw;

	if (!mode_params || !dps)
		return QDF_STATUS_E_INVAL;
	if (mode_length < WLAN_UHR_DPS_OP_PARAM_LEN) {
		pe_err("Insufficient DPS mode data, need %d, have %d",
		       WLAN_UHR_DPS_OP_PARAM_LEN, mode_length);
		return QDF_STATUS_E_INVAL;
	}
	qdf_mem_zero(dps, sizeof(*dps));
	qdf_mem_copy(&raw, mode_params, sizeof(raw));
	dps->dps_padding_delay =
		QDF_GET_BITS(raw, WLAN_UHR_DPS_PADDING_DELAY_IDX,
			     WLAN_UHR_DPS_PADDING_DELAY_BITS);
	dps->dps_transition_delay =
		QDF_GET_BITS(raw, WLAN_UHR_DPS_TRANS_DELAY_IDX,
			     WLAN_UHR_DPS_TRANS_DELAY_BITS);
	dps->icf_required =
		QDF_GET_BITS(raw, WLAN_UHR_DPS_ICF_REQ_IDX,
			     WLAN_UHR_DPS_ICF_REQ_BITS);
	dps->parameterize_mode =
		QDF_GET_BITS(raw, WLAN_UHR_DPS_PARAM_MODE_IDX,
			     WLAN_UHR_DPS_PARAM_MODE_BITS);
	dps->lc_mode_bandwidth =
		QDF_GET_BITS(raw, WLAN_UHR_DPS_LC_BW_IDX,
			     WLAN_UHR_DPS_LC_BW_BITS);
	dps->lc_mode_nss =
		QDF_GET_BITS(raw, WLAN_UHR_DPS_LC_NSS_IDX,
			     WLAN_UHR_DPS_LC_NSS_BITS);
	dps->lc_mode_mcs =
		QDF_GET_BITS(raw, WLAN_UHR_DPS_LC_MCS_IDX,
			     WLAN_UHR_DPS_LC_MCS_BITS);
	dps->mobile_ap_dps_static_hcm =
		QDF_GET_BITS(raw, WLAN_UHR_DPS_MOBILE_AP_HCM_IDX,
			     WLAN_UHR_DPS_MOBILE_AP_HCM_BITS);
	dps->present = true;
	pe_debug("DPS: padding=%d trans=%d icf=%d param=%d lc_bw=%d lc_nss=%d lc_mcs=%d hcm=%d",
		 dps->dps_padding_delay, dps->dps_transition_delay,
		 dps->icf_required, dps->parameterize_mode,
		 dps->lc_mode_bandwidth, dps->lc_mode_nss,
		 dps->lc_mode_mcs, dps->mobile_ap_dps_static_hcm);
	return QDF_STATUS_SUCCESS;
}

/**
 * lim_parse_uhr_mode_npca() - Parse NPCA Operation Parameters from a UHR
 *                             Parameter Update IE mode tuple
 * @mode_params: pointer to the raw mode parameter bytes for this tuple
 * @mode_length: number of valid bytes at @mode_params
 * @npca: output structure to populate with parsed NPCA parameters
 *
 * Parses the NPCA Operation Parameters field carried in an NPCA mode tuple of
 * the UHR Parameter Update IE into @npca.  The mandatory base is 4 octets;
 * when disabled_subchan_bmap_present is set a further 2-octet disabled
 * subchannel bitmap is appended.  Field offsets follow the WLAN_UHR_NPCA_*
 * constants defined in wlan_cmn_ieee80211.h which track IEEE P802.11bn/D1.4
 * Table 9-ccd (NPCA Operation Parameters field format), p. 434.
 *
 * Return: QDF_STATUS_SUCCESS on success, QDF_STATUS_E_INVAL if @mode_params
 * or @npca is NULL, or if @mode_length is less than the required minimum.
 */
static QDF_STATUS lim_parse_uhr_mode_npca(uint8_t *mode_params,
					  uint8_t mode_length,
					  struct wlan_uhr_npca_op_params *npca)
{
	uint64_t raw = 0;

	if (!mode_params || !npca)
		return QDF_STATUS_E_INVAL;
	if (mode_length < WLAN_UHR_NPCA_OP_PARAM_BASE_LEN) {
		pe_err("Insufficient NPCA mode data, need %d, have %d",
		       WLAN_UHR_NPCA_OP_PARAM_BASE_LEN, mode_length);
		return QDF_STATUS_E_INVAL;
	}
	qdf_mem_zero(npca, sizeof(*npca));
	qdf_mem_copy(&raw, mode_params, WLAN_UHR_NPCA_OP_PARAM_BASE_LEN);
	npca->npca_primary_channel =
		QDF_GET_BITS64(raw, WLAN_UHR_NPCA_PRIMARY_CH_IDX,
			       WLAN_UHR_NPCA_PRIMARY_CH_BITS);
	npca->npca_min_duration_threshold =
		QDF_GET_BITS64(raw, WLAN_UHR_NPCA_MIN_DUR_TH_IDX,
			       WLAN_UHR_NPCA_MIN_DUR_TH_BITS);
	npca->npca_switch_delay =
		QDF_GET_BITS64(raw, WLAN_UHR_NPCA_SWITCH_DELAY_IDX,
			       WLAN_UHR_NPCA_SWITCH_DELAY_BITS);
	npca->npca_switch_back_delay =
		QDF_GET_BITS64(raw, WLAN_UHR_NPCA_SWITCHBACK_DELAY_IDX,
			       WLAN_UHR_NPCA_SWITCHBACK_DELAY_BITS);
	npca->initial_npca_qsrc =
		QDF_GET_BITS64(raw, WLAN_UHR_NPCA_INIT_QSRC_IDX,
			       WLAN_UHR_NPCA_INIT_QSRC_BITS);
	npca->moplen_npca =
		QDF_GET_BITS64(raw, WLAN_UHR_NPCA_MOPLEN_IDX,
			       WLAN_UHR_NPCA_MOPLEN_BITS);
	npca->disabled_subchan_bmap_present =
		QDF_GET_BITS64(raw, WLAN_UHR_NPCA_DSBMP_PRESENT_IDX,
			       WLAN_UHR_NPCA_DSBMP_PRESENT_BITS);
	if (npca->disabled_subchan_bmap_present) {
		if (mode_length < WLAN_UHR_NPCA_OP_PARAM_LEN) {
			pe_err("Insufficient NPCA data for bitmap, need %d, have %d",
			       WLAN_UHR_NPCA_OP_PARAM_LEN, mode_length);
			return QDF_STATUS_E_INVAL;
		}
		raw = 0;
		qdf_mem_copy(&raw, mode_params, WLAN_UHR_NPCA_OP_PARAM_LEN);
		npca->disabled_subchannel_bitmap =
			QDF_GET_BITS64(raw, WLAN_UHR_NPCA_DSBMP_IDX,
				       WLAN_UHR_NPCA_DSBMP_BITS);
	}
	npca->present = true;
	pe_debug("NPCA: primary_ch=%d switch_delay=%d switch_back=%d",
		 npca->npca_primary_channel, npca->npca_switch_delay,
		 npca->npca_switch_back_delay);
	return QDF_STATUS_SUCCESS;
}

/**
 * lim_parse_uhr_mode_duo() - Parse DUO Operation Parameters from a UHR
 *                            Parameter Update IE mode tuple
 * @mode_params: pointer to the raw mode parameter bytes for this tuple
 * @mode_length: number of valid bytes at @mode_params
 * @duo: output structure to populate with parsed DUO parameters
 *
 * Parses the DUO (Dual Uplink/Downlink Operation) parameters carried in a
 * DUO mode tuple of the UHR Parameter Update IE into @duo.  The mandatory
 * minimum is 1 octet (max_standalone_du); a second octet carrying the OBSRP
 * flag is optional and consumed when @mode_length > 1.  Field layout follows
 * WLAN_UHR_DUO_OP_PARAM_MIN_LEN and the wlan_uhr_duo_mode_params struct which
 * track IEEE P802.11bn/D1.4 Table 9-ccf (DUO Operation Parameters field
 * format), p. 441.
 *
 * Return: QDF_STATUS_SUCCESS on success, QDF_STATUS_E_INVAL if @mode_params
 * or @duo is NULL, or if @mode_length is less than
 * WLAN_UHR_DUO_OP_PARAM_MIN_LEN.
 */
static QDF_STATUS lim_parse_uhr_mode_duo(uint8_t *mode_params,
					 uint8_t mode_length,
					 struct wlan_uhr_duo_mode_params *duo)
{
	if (!mode_params || !duo)
		return QDF_STATUS_E_INVAL;
	if (mode_length < WLAN_UHR_DUO_OP_PARAM_MIN_LEN) {
		pe_err("Insufficient DUO mode data");
		return QDF_STATUS_E_INVAL;
	}
	qdf_mem_zero(duo, sizeof(*duo));
	duo->max_standalone_du = mode_params[0];
	if (mode_length > 1)
		duo->obsrp = mode_params[1];
	duo->present = true;
	pe_debug("DUO: max_standalone_du=%d obsrp=%d",
		 duo->max_standalone_du, duo->obsrp);
	return QDF_STATUS_SUCCESS;
}

/**
 * lim_parse_uhr_mode_p_edca() - Parse P-EDCA Operation Parameters from a
 *                               UHR Parameter Update IE mode tuple
 * @mode_params: pointer to the raw mode parameter bytes for this tuple
 * @mode_length: number of valid bytes at @mode_params
 * @p_edca: output structure to populate with parsed P-EDCA parameters
 *
 * Parses the 3-octet Parameterized-EDCA Operation Parameters field carried
 * in a P-EDCA mode tuple of the UHR Parameter Update IE into @p_edca.
 * Extracted fields include ECWmin, ECWmax, AIFSN, CW_DS, PSRC threshold and
 * QSRC threshold.  Field offsets follow the WLAN_UHR_PEDCA_* constants
 * defined in wlan_cmn_ieee80211.h which track IEEE P802.11bn/D1.4 Table 9-cch
 * (P-EDCA Operation Parameters field format), p. 445.
 *
 * Return: QDF_STATUS_SUCCESS on success, QDF_STATUS_E_INVAL if @mode_params
 * or @p_edca is NULL, or if @mode_length is less than
 * WLAN_UHR_PEDCA_OP_PARAM_LEN.
 */
static QDF_STATUS lim_parse_uhr_mode_p_edca(
				uint8_t *mode_params,
				uint8_t mode_length,
				struct wlan_uhr_pedca_op_params *p_edca)
{
	uint32_t raw = 0;

	if (!mode_params || !p_edca)
		return QDF_STATUS_E_INVAL;
	if (mode_length < WLAN_UHR_PEDCA_OP_PARAM_LEN) {
		pe_err("Insufficient P-EDCA mode data, need %d, have %d",
		       WLAN_UHR_PEDCA_OP_PARAM_LEN, mode_length);
		return QDF_STATUS_E_INVAL;
	}
	qdf_mem_zero(p_edca, sizeof(*p_edca));
	qdf_mem_copy(&raw, mode_params, WLAN_UHR_PEDCA_OP_PARAM_LEN);
	p_edca->ecw_min =
		QDF_GET_BITS(raw, WLAN_UHR_PEDCA_ECWMIN_IDX,
			     WLAN_UHR_PEDCA_ECWMIN_BITS);
	p_edca->ecw_max =
		QDF_GET_BITS(raw, WLAN_UHR_PEDCA_ECWMAX_IDX,
			     WLAN_UHR_PEDCA_ECWMAX_BITS);
	p_edca->aifsn =
		QDF_GET_BITS(raw, WLAN_UHR_PEDCA_AIFSN_IDX,
			     WLAN_UHR_PEDCA_AIFSN_BITS);
	p_edca->cw_ds =
		QDF_GET_BITS(raw, WLAN_UHR_PEDCA_CWDS_IDX,
			     WLAN_UHR_PEDCA_CWDS_BITS);
	p_edca->psrc_threshold =
		QDF_GET_BITS(raw, WLAN_UHR_PEDCA_PSRC_TH_IDX,
			     WLAN_UHR_PEDCA_PSRC_TH_BITS);
	p_edca->qsrc_threshold =
		QDF_GET_BITS(raw, WLAN_UHR_PEDCA_QSRC_TH_IDX,
			     WLAN_UHR_PEDCA_QSRC_TH_BITS);
	p_edca->present = true;
	pe_debug("P-EDCA: cwmin=%d cwmax=%d aifsn=%d cw_ds=%d",
		 p_edca->ecw_min, p_edca->ecw_max,
		 p_edca->aifsn, p_edca->cw_ds);
	return QDF_STATUS_SUCCESS;
}

/**
 * lim_parse_uhr_mode_dbe() - Parse DBE Operation Parameters from a UHR
 *                            Parameter Update IE mode tuple
 * @mode_params: pointer to the raw mode parameter bytes for this tuple
 * @mode_length: number of valid bytes at @mode_params
 * @dbe: output structure to populate with parsed DBE parameters
 *
 * Parses the 3-octet DBE (Dynamic Bandwidth Extension) Operation Parameters
 * field carried in a DBE mode tuple of the UHR Parameter Update IE into @dbe.
 * Extracted fields include dbe_bandwidth, disabled_subchan_bmap_present and,
 * when present, the 16-bit disabled subchannel bitmap.  Field offsets follow
 * the WLAN_UHR_DBE_* constants defined in wlan_cmn_ieee80211.h which track
 * IEEE P802.11bn/D1.4 Table 9-cck (DBE Operation Parameters field format),
 * p. 452.
 *
 * Return: QDF_STATUS_SUCCESS on success, QDF_STATUS_E_INVAL if @mode_params
 * or @dbe is NULL, or if @mode_length is less than WLAN_UHR_DBE_OP_PARAM_LEN.
 */
static QDF_STATUS lim_parse_uhr_mode_dbe(uint8_t *mode_params,
					 uint8_t mode_length,
					 struct wlan_uhr_dbe_op_params *dbe)
{
	uint32_t raw = 0;

	if (!mode_params || !dbe)
		return QDF_STATUS_E_INVAL;
	if (mode_length < WLAN_UHR_DBE_OP_PARAM_LEN) {
		pe_err("Insufficient DBE mode data, need %d, have %d",
		       WLAN_UHR_DBE_OP_PARAM_LEN, mode_length);
		return QDF_STATUS_E_INVAL;
	}
	qdf_mem_zero(dbe, sizeof(*dbe));
	qdf_mem_copy(&raw, mode_params, WLAN_UHR_DBE_OP_PARAM_LEN);
	dbe->dbe_bandwidth =
		QDF_GET_BITS(raw, WLAN_UHR_DBE_BW_IDX,
			     WLAN_UHR_DBE_BW_BITS);
	dbe->disabled_subchan_bmap_present =
		QDF_GET_BITS(raw, WLAN_UHR_DBE_DSBMP_PRESENT_IDX,
			     WLAN_UHR_DBE_DSBMP_PRESENT_BITS);
	dbe->disabled_subchannel_bitmap =
		QDF_GET_BITS(raw, WLAN_UHR_DBE_DSBMP_IDX,
			     WLAN_UHR_DBE_DSBMP_BITS);
	dbe->present = true;
	pe_debug("DBE: bandwidth=%d bitmap=0x%04x",
		 dbe->dbe_bandwidth, dbe->disabled_subchannel_bitmap);
	return QDF_STATUS_SUCCESS;
}

/**
 * lim_parse_uhr_mode_tuple() - Dispatch mode-specific parser for one UHR
 *                              Parameter Update IE mode tuple
 * @tuple: pointer to a fully populated wlan_uhr_param_update_mode_tuple whose
 *         mode_id, mode_enable, mode_update, mode_length and mode_params fields
 *         have already been extracted from the raw IE by the caller
 *
 * Acts as the central dispatcher for per-mode UHR parameter parsing.
 * Inspects @tuple->mode_id and calls the corresponding lim_parse_uhr_mode_*()
 * helper.  For AP PUO (mode 5) and ELR Reception (mode 6) only the enable
 * flag is logged since those modes carry no parameter bytes.  Unknown mode IDs
 * are logged as warnings and QDF_STATUS_E_NOSUPPORT is returned; the caller
 * treats this as non-fatal so that later tuples in the same IE are still
 * processed.  Mode ID assignments follow IEEE P802.11bn/D1.4 Table 9-ccb
 * (UHR Mode Tuple Control field), p. 426.
 *
 * Return: QDF_STATUS_SUCCESS on success, QDF_STATUS_E_INVAL if @tuple is NULL
 * or carries no mode parameters when one is expected, QDF_STATUS_E_NOSUPPORT
 * for an unrecognised mode ID.
 */
static QDF_STATUS
lim_parse_uhr_mode_tuple(struct wlan_uhr_param_update_mode_tuple *tuple)
{
	QDF_STATUS status = QDF_STATUS_SUCCESS;
	struct wlan_uhr_dps_op_params dps;
	struct wlan_uhr_npca_op_params npca;
	struct wlan_uhr_duo_mode_params duo;
	struct wlan_uhr_pedca_op_params p_edca;
	struct wlan_uhr_dbe_op_params dbe;

	if (!tuple)
		return QDF_STATUS_E_INVAL;
	if (!tuple->mode_params || tuple->mode_length == 0) {
		pe_debug("No mode parameters for mode_id=%d", tuple->mode_id);
		return QDF_STATUS_SUCCESS;
	}
	switch (tuple->mode_id) {
	case WLAN_UHR_MODE_DPS:
		status = lim_parse_uhr_mode_dps(tuple->mode_params,
						tuple->mode_length, &dps);
		break;
	case WLAN_UHR_MODE_NPCA:
		status = lim_parse_uhr_mode_npca(tuple->mode_params,
						 tuple->mode_length, &npca);
		break;
	case WLAN_UHR_MODE_DUO:
		status = lim_parse_uhr_mode_duo(tuple->mode_params,
						tuple->mode_length, &duo);
		break;
	case WLAN_UHR_MODE_P_EDCA:
		status = lim_parse_uhr_mode_p_edca(tuple->mode_params,
						   tuple->mode_length, &p_edca);
		break;
	case WLAN_UHR_MODE_DBE:
		status = lim_parse_uhr_mode_dbe(tuple->mode_params,
						tuple->mode_length, &dbe);
		break;
	case WLAN_UHR_MODE_AP_PUO:
		pe_debug("AP PUO mode: %s",
			 tuple->mode_enable ? "enabled" : "disabled");
		break;
	case WLAN_UHR_MODE_ELR_RECEPTION:
		pe_debug("ELR Reception mode: %s",
			 tuple->mode_enable ? "enabled" : "disabled");
		break;
	default:
		pe_warn("Unknown UHR mode_id=%d", tuple->mode_id);
		status = QDF_STATUS_E_NOSUPPORT;
		break;
	}
	return status;
}

QDF_STATUS lim_process_ecu_in_beacon(uint8_t *pos, uint8_t *end)
{
	uint8_t *ie_ptr;
	uint8_t *ie_data;
	uint8_t tuple_idx = 0;
	uint16_t remaining_len;
	uint16_t ie_len;
	QDF_STATUS status = QDF_STATUS_SUCCESS;
	struct wlan_uhr_param_update_ie uhr_param_update;

	if (!pos || !end || pos >= end) {
		pe_err("Invalid input parameters");
		return QDF_STATUS_E_INVAL;
	}

	qdf_mem_zero(&uhr_param_update, sizeof(uhr_param_update));

	ie_ptr = (uint8_t *)pos;
	while (ie_ptr < end) {
		ie_ptr = (uint8_t *)wlan_get_ie_ptr_from_eid(
					WLAN_ELEMID_EXTN_ELEM,
					ie_ptr, end - ie_ptr);
		if (!ie_ptr)
			break;
		if (ie_ptr[TAG_LEN_POS] >= 1 &&
		    ie_ptr[2] == WLAN_EXTN_ELEMID_UHR_PARAM_UPDATE)
			break;
		ie_ptr += ie_ptr[TAG_LEN_POS] + MIN_IE_LEN;
	}

	if (!ie_ptr || ie_ptr >= end) {
		pe_debug("UHR param update IE (ext_id=0x%02x) not found",
			 WLAN_EXTN_ELEMID_UHR_PARAM_UPDATE);
		return QDF_STATUS_E_NOSUPPORT;
	}

	ie_len = ie_ptr[TAG_LEN_POS];
	if (ie_len < WLAN_UHR_PARAM_UPDATE_MIN_LEN) {
		pe_err("Invalid UHR param update length: %d (need >= %d)",
		       ie_len, WLAN_UHR_PARAM_UPDATE_MIN_LEN);
		return QDF_STATUS_E_INVAL;
	}

	if ((ie_ptr + ie_len + MIN_IE_LEN) > end) {
		pe_err("UHR param update IE truncated");
		return QDF_STATUS_E_INVAL;
	}

	uhr_param_update.countdown_timer =
		ie_ptr[WLAN_UHR_PARAM_UPDATE_COUNTDOWN_OFFSET];
	uhr_param_update.present = true;

	ie_data = &ie_ptr[WLAN_UHR_PARAM_UPDATE_TUPLES_OFFSET];
	remaining_len = ie_len - WLAN_UHR_PARAM_UPDATE_HDR_OVERHEAD;

	while (remaining_len > 0 &&
	       tuple_idx < WLAN_UHR_PARAM_UPDATE_MAX_TUPLES) {
		struct wlan_uhr_param_update_mode_tuple *tuple =
			&uhr_param_update.mode_tuples[tuple_idx];

		if (remaining_len < WLAN_UHR_MODE_TUPLE_HDR_SIZE) {
			pe_err_rl("Insufficient data for mode tuple %d, remaining %d",
				  tuple_idx, remaining_len);
			status = QDF_STATUS_E_INVAL;
			break;
		}

		tuple->mode_id =
			QDF_GET_BITS(ie_data[0],
				     WLAN_UHR_MODE_TUPLE_CTRL_ID_IDX,
				     WLAN_UHR_MODE_TUPLE_CTRL_ID_BITS);
		tuple->mode_enable =
			QDF_GET_BITS(ie_data[0],
				     WLAN_UHR_MODE_TUPLE_CTRL_ENABLE_IDX,
				     WLAN_UHR_MODE_TUPLE_CTRL_ENABLE_BITS);
		tuple->mode_update =
			QDF_GET_BITS(ie_data[0],
				     WLAN_UHR_MODE_TUPLE_CTRL_UPDATE_IDX,
				     WLAN_UHR_MODE_TUPLE_CTRL_UPDATE_BITS);
		tuple->mode_length = ie_data[1];

		ie_data += WLAN_UHR_MODE_TUPLE_HDR_SIZE;
		remaining_len -= WLAN_UHR_MODE_TUPLE_HDR_SIZE;

		if (tuple->mode_length > 0) {
			if (remaining_len < tuple->mode_length) {
				pe_err_rl("Insufficient data for mode params, tuple %d, need %d, have %d",
					  tuple_idx, tuple->mode_length,
					  remaining_len);
				status = QDF_STATUS_E_INVAL;
				break;
			}
			if (tuple->mode_length > WLAN_UHR_MODE_PARAMS_MAX_LEN) {
				pe_err_rl("Mode params too large for tuple %d: %d > %d",
					  tuple_idx, tuple->mode_length,
					  WLAN_UHR_MODE_PARAMS_MAX_LEN);
				status = QDF_STATUS_E_INVAL;
				break;
			}
			qdf_mem_copy(tuple->mode_params_buf, ie_data,
				     tuple->mode_length);
			tuple->mode_params = tuple->mode_params_buf;
			ie_data += tuple->mode_length;
			remaining_len -= tuple->mode_length;
		} else {
			tuple->mode_params = NULL;
		}

		pe_debug("Mode tuple %d: id=%d enable=%d update=%d len=%d",
			 tuple_idx, tuple->mode_id, tuple->mode_enable,
			 tuple->mode_update, tuple->mode_length);

		if (QDF_IS_STATUS_ERROR(lim_parse_uhr_mode_tuple(tuple)))
			pe_warn("Failed to parse mode tuple %d (mode_id=%d)",
				tuple_idx, tuple->mode_id);

		tuple_idx++;
	}

	if (remaining_len > 0 && tuple_idx >= WLAN_UHR_PARAM_UPDATE_MAX_TUPLES)
		pe_warn("UHR param update has more than %d mode tuples, ignoring remaining",
			WLAN_UHR_PARAM_UPDATE_MAX_TUPLES);

	uhr_param_update.mode_tuple_count = tuple_idx;

	pe_debug("UHR param update parsed: countdown=%d, tuple_count=%d",
		 uhr_param_update.countdown_timer,
		 uhr_param_update.mode_tuple_count);

	return status;
}
#endif

/**
 * lim_send_mlo_ie_update() - mlo ie is changed, populate new beacon template
 * @session: pe session
 *
 * Return: void
 */
static void lim_send_mlo_ie_update(struct mac_context *mac_ctx,
				   struct pe_session *session)
{
	if (QDF_IS_STATUS_ERROR(
		sch_set_fixed_beacon_fields(mac_ctx, session))) {
		pe_err("Unable to update mlo IE in beacon");
		return;
	}

	lim_send_beacon_ind(mac_ctx, session, REASON_MLO_IE_UPDATE);
}

QDF_STATUS lim_partner_link_info_change(struct wlan_objmgr_vdev *vdev)
{
	struct pe_session *session;
	struct mac_context *mac;

	mac = cds_get_context(QDF_MODULE_ID_PE);
	if (!mac) {
		pe_err("mac ctx is null");
		return QDF_STATUS_E_INVAL;
	}
	if (!vdev) {
		pe_err("vdev is null");
		return QDF_STATUS_E_INVAL;
	}
	session = pe_find_session_by_vdev_id(
			mac, vdev->vdev_objmgr.vdev_id);
	if (!session) {
		pe_err("session is NULL");
		return QDF_STATUS_E_INVAL;
	}

	if (session->mlo_link_info.bcn_tmpl_exist)
		lim_send_mlo_ie_update(mac, session);

	return QDF_STATUS_SUCCESS;
}

void lim_mlo_release_vdev_ref(struct wlan_objmgr_vdev *vdev)
{
	wlan_objmgr_vdev_release_ref(vdev, WLAN_MLO_MGR_ID);
}

struct pe_session *pe_find_partner_session_by_link_id(
			struct pe_session *session, uint8_t link_id)
{
	struct wlan_objmgr_vdev *vdev;
	struct mac_context *mac;
	struct pe_session *partner_session;

	mac = cds_get_context(QDF_MODULE_ID_PE);
	if (!mac) {
		pe_err("mac ctx is null");
		return NULL;
	}

	if (!session) {
		pe_err("session is null");
		return NULL;
	}

	vdev = mlo_get_vdev_by_link_id(session->vdev, link_id,
				       WLAN_MLO_MGR_ID);

	if (!vdev) {
		pe_err("vdev is null");
		return NULL;
	}

	partner_session = pe_find_session_by_vdev_id(
			mac, vdev->vdev_objmgr.vdev_id);

	if (!partner_session)
		wlan_objmgr_vdev_release_ref(vdev, WLAN_MLO_MGR_ID);

	return partner_session;
}

void lim_get_mlo_vdev_list(struct pe_session *session, uint16_t *vdev_count,
			   struct wlan_objmgr_vdev **wlan_vdev_list)
{
	mlo_ap_get_vdev_list(session->vdev, vdev_count,
			     wlan_vdev_list);
}

/**
 * lim_mlo_get_assoc_link_session_sta_ds() - get assoc link session and sta ds
 * @session: pe session
 * @partner_peer_idx: aid
 * @assoc_session: assoc link session
 * @assoc_sta: assoc sta ds
 *
 * Return: void
 */
static void lim_mlo_get_assoc_link_session_sta_ds(
				struct pe_session *session,
				uint16_t partner_peer_idx,
				struct pe_session **assoc_session,
				tpDphHashNode *assoc_sta)
{
	struct wlan_mlo_peer_context *mlo_peer_ctx;
	struct wlan_objmgr_peer *peer;
	uint16_t aid = 0;
	struct mac_context *mac;
	struct wlan_objmgr_vdev *vdev;
	struct pe_session *partner_session;

	*assoc_session = NULL;
	*assoc_sta = NULL;
	mac = cds_get_context(QDF_MODULE_ID_PE);
	if (!mac) {
		pe_err("mac ctx is null");
		return;
	}
	if (!session) {
		pe_err("session is NULL");
		return;
	}

	mlo_peer_ctx = wlan_mlo_get_mlpeer_by_aid(session->vdev->mlo_dev_ctx,
						  partner_peer_idx);
	if (!mlo_peer_ctx) {
		pe_err("mlo peer ctx is null");
		return;
	}
	peer = wlan_mlo_peer_get_assoc_peer(mlo_peer_ctx);
	if (!peer) {
		pe_err("peer is null");
		return;
	}
	vdev = wlan_peer_get_vdev(peer);
	if (!vdev) {
		pe_err("vdev is null");
		return;
	}
	partner_session = pe_find_session_by_vdev_id(
				mac, vdev->vdev_objmgr.vdev_id);

	if (!partner_session) {
		pe_err("assoc session is null");
		return;
	}
	*assoc_sta = dph_lookup_hash_entry(mac, peer->macaddr, &aid,
					   &partner_session->dph.dphHashTable);
	*assoc_session = partner_session;
}

/**
 * lim_mlo_update_cleanup_trigger () - update clean up trigger
 * @session: pointer to session
 * @sta_ds: sta ds
 * @clnup_tri: clean up trigger
 *
 * Return: Void
 */
static void lim_mlo_update_cleanup_trigger(struct pe_session *session,
					   tpDphHashNode sta_ds,
					   uint16_t clnup_tri)
{
	tpDphHashNode assoc_sta = NULL;
	struct pe_session *link_session;
	struct pe_session *assoc_session = NULL;
	struct mac_context *mac_ctx;
	tpDphHashNode link_sta;
	uint8_t link_id;
	int link;
	uint8_t *sta_addr;
	uint16_t assoc_id;

	mac_ctx = cds_get_context(QDF_MODULE_ID_PE);
	if (!mac_ctx) {
		pe_err("mac ctx is null");
		return;
	}
	if (!session) {
		pe_err("session is null");
		return;
	}
	if (!sta_ds) {
		pe_err("sta ds is null");
		return;
	}

	if (lim_is_mlo_recv_assoc(sta_ds)) {
		assoc_sta = sta_ds;
	} else {
		lim_mlo_get_assoc_link_session_sta_ds(session, sta_ds->assocId,
						      &assoc_session,
						      &assoc_sta);
		if (!assoc_sta) {
			pe_err("assoc link sta ds is null");
			return;
		}

		assoc_sta->mlmStaContext.cleanupTrigger = clnup_tri;
	}
	for (link = 0; link < assoc_sta->mlo_info.num_partner_links; link++) {
		link_id = assoc_sta->mlo_info.partner_link_info[link].link_id;
		link_session = pe_find_partner_session_by_link_id(session,
								  link_id);
		if (!link_session)
			continue;
		sta_addr =
		    assoc_sta->mlo_info.partner_link_info[link].link_addr.bytes;
		link_sta = dph_lookup_hash_entry(
				mac_ctx,
				sta_addr,
				&assoc_id,
				&link_session->dph.dphHashTable);
		if (!link_sta || link_sta == sta_ds) {
			lim_mlo_release_vdev_ref(link_session->vdev);
			continue;
		}
		link_sta->mlmStaContext.cleanupTrigger = clnup_tri;
		lim_mlo_release_vdev_ref(link_session->vdev);
	}
}

void lim_mlo_notify_peer_disconn(struct pe_session *pe_session,
				 tpDphHashNode sta_ds)
{
	struct wlan_objmgr_peer *peer;
	struct mac_context *mac_ctx;

	if (!pe_session) {
		pe_err("pe session is null");
		return;
	}
	if (!sta_ds) {
		pe_err("sta ds is null");
		return;
	}
	mac_ctx = pe_session->mac_ctx;
	if (!mac_ctx) {
		pe_err("mac context is null");
		return;
	}

	peer = wlan_objmgr_get_peer_by_mac(mac_ctx->psoc,
					   sta_ds->staAddr,
					   WLAN_LEGACY_MAC_ID);
	if (!peer) {
		pe_err("peer is null");
		return;
	}

	if (wlan_peer_mlme_flag_ext_get(peer, WLAN_PEER_FEXT_MLO)) {
		if (wlan_vdev_mlme_is_mlo_ap(pe_session->vdev))
			lim_mlo_update_cleanup_trigger(
					pe_session, sta_ds,
					sta_ds->mlmStaContext.cleanupTrigger);
		wlan_mlo_partner_peer_disconnect_notify(peer);
	}

	wlan_objmgr_peer_release_ref(peer, WLAN_LEGACY_MAC_ID);
}

void lim_mlo_sta_notify_peer_disconn(struct pe_session *pe_session)
{
	struct wlan_objmgr_peer *peer;
	struct mac_context *mac_ctx;

	if (!pe_session) {
		pe_err("pe session is null");
		return;
	}
	mac_ctx = pe_session->mac_ctx;
	if (!mac_ctx) {
		pe_err("mac context is null");
		return;
	}

	peer = wlan_objmgr_get_peer_by_mac(mac_ctx->psoc,
					   pe_session->bssId,
					   WLAN_LEGACY_MAC_ID);
	if (!peer) {
		pe_err("peer is null");
		return;
	}

	if (wlan_peer_mlme_flag_ext_get(peer, WLAN_PEER_FEXT_MLO))
		wlan_mlo_partner_peer_disconnect_notify(peer);

	wlan_objmgr_peer_release_ref(peer, WLAN_LEGACY_MAC_ID);
}

QDF_STATUS
lim_mlo_roam_store_nss_from_reassoc_req(struct mac_context *mac_ctx,
					struct roam_offload_synch_ind *roam_sync,
					uint8_t subtype,
					tpSirAssocReq assoc_req)
{
	QDF_STATUS st = QDF_STATUS_SUCCESS;
	enum wlan_status_code parse_status;
	uint8_t idx, tx_nss, rx_nss, *frame, *orig_frame;
	struct wlan_objmgr_vdev *vdev, *roam_vdev;
	struct sir_dot11f_nss_info nss_ies;
	struct ml_setup_link_param *ml_link;
	qdf_size_t frame_len, orig_frame_len = roam_sync->reassoc_req_length;
	uint16_t hdr_len = sizeof(tSirMacMgmtHdr);

	frame = qdf_mem_malloc(orig_frame_len);
	if (!frame)
		return QDF_STATUS_E_NOMEM;

	roam_vdev = wlan_objmgr_get_vdev_by_id_from_psoc(mac_ctx->psoc,
							 roam_sync->roamed_vdev_id,
							 WLAN_LEGACY_MAC_ID);
	if (!roam_vdev) {
		qdf_mem_free(frame);
		pe_debug("VDEV not found for %d", roam_sync->roamed_vdev_id);
		return QDF_STATUS_E_NULL_VALUE;
	}

	if (orig_frame_len < hdr_len) {
		pe_err("reassoc_req_length %zu < hdr_len %u, abort roam sync",
		       orig_frame_len, (unsigned int)hdr_len);
		qdf_mem_free(frame);
		wlan_objmgr_vdev_release_ref(roam_vdev, WLAN_LEGACY_MAC_ID);
		return QDF_STATUS_E_INVAL;
	}

	orig_frame = (uint8_t *)roam_sync + roam_sync->reassoc_req_offset;

	for (idx = 0; idx < roam_sync->num_setup_links; idx++) {
		ml_link = &roam_sync->ml_link[idx];
		if (roam_sync->roamed_vdev_id == ml_link->vdev_id) {
			frame_len = orig_frame_len;
			qdf_mem_copy(frame, orig_frame, frame_len);
		} else {
			st = util_gen_link_assoc_req(orig_frame + hdr_len,
						     orig_frame_len - hdr_len,
						     subtype == LIM_REASSOC,
						     ml_link->link_id,
						     ml_link->self_link_addr,
						     frame, orig_frame_len,
						     &frame_len);
			if (QDF_IS_STATUS_ERROR(st))
				goto cleanup;
		}

		parse_status =
		    lim_convert_assoc_req_frame_to_struct(mac_ctx,
							  frame + hdr_len,
							  frame_len - hdr_len,
							  subtype,
							  ml_link->channel.mhz,
							  assoc_req);
		if (parse_status != STATUS_SUCCESS) {
			st = QDF_STATUS_E_FAILURE;
			goto cleanup;
		}

		st = mlme_get_vdev_nss_by_freq_from_ini(roam_vdev,
							ml_link->channel.mhz,
							&tx_nss, &rx_nss);
		if (QDF_IS_STATUS_ERROR(st)) {
			pe_debug("Failed to fetch vdev %d nss for freq %d",
				 roam_sync->roamed_vdev_id,
				 ml_link->channel.mhz);
			st = QDF_STATUS_E_FAILURE;
			goto cleanup;
		}

		LIM_PARSE_MCS_IES_FOR_NSS(&nss_ies, assoc_req,
					  MLME_DOT11_MODE_11BE);
		tx_nss = QDF_MIN(tx_nss, nss_ies.cap_tx_nss);
		rx_nss = QDF_MIN(rx_nss, nss_ies.cap_rx_nss);
		ml_link->cap_tx_nss = tx_nss;
		ml_link->cap_rx_nss = rx_nss;

		if (ml_link->vdev_id == WLAN_INVALID_VDEV_ID)
			continue;

		vdev = wlan_objmgr_get_vdev_by_id_from_psoc(mac_ctx->psoc,
							    ml_link->vdev_id,
							    WLAN_LEGACY_MAC_ID);
		if (!vdev) {
			pe_debug("Failed to get VDEV for %d", ml_link->vdev_id);
			st = QDF_STATUS_E_NULL_VALUE;
			goto cleanup;
		}

		st = wlan_vdev_mlme_set_bss_nss_params(vdev, tx_nss, rx_nss,
						       tx_nss, rx_nss);
		if (QDF_IS_STATUS_ERROR(st)) {
			wlan_objmgr_vdev_release_ref(vdev, WLAN_LEGACY_MAC_ID);
			pe_debug("VDEV %d failed to set curr bss nss %d",
				 ml_link->vdev_id, st);
			goto cleanup;
		}

		wlan_objmgr_vdev_release_ref(vdev, WLAN_LEGACY_MAC_ID);
	}

	/*
	 * ml_link->cap_tx_nss/cap_rx_nss (per link, saved above) is where
	 * the extracted-and-saved final NSS lives, and for the reporting
	 * link specifically, that same save already landed on roam_vdev's
	 * own stored NSS too (same vdev, same underlying vdev_mlme object).
	 * De-symmetrize the whole reassoc req frame in one pass: roam_vdev
	 * carries the "outside"/reporting caps, and the MLO manager is used
	 * to resolve each Per-STA Profile's own NSS by link_id.
	 */
	lim_desymmetrize_assocreq_frame_nss(roam_vdev, orig_frame + hdr_len,
					    orig_frame_len - hdr_len,
					    subtype == LIM_REASSOC);

cleanup:
	qdf_mem_free(frame);
	wlan_objmgr_vdev_release_ref(roam_vdev, WLAN_LEGACY_MAC_ID);

	return st;
}

static void
lim_rebuild_mlo_ie_in_place(struct wlan_assocreq_phy_caps *caps)
{
	uint8_t *rebuilt;
	qdf_size_t rebuilt_len = 0;
	QDF_STATUS status;

	if (!caps->mlo_ie || !caps->mlo_span)
		return;

	rebuilt = qdf_mem_malloc(caps->mlo_span);
	if (!rebuilt)
		return;

	status = util_assocreq_build_mlo_ie(caps, rebuilt, caps->mlo_span,
					    &rebuilt_len);
	if (QDF_IS_STATUS_ERROR(status)) {
		pe_err("Failed to re-fragment de-symmetrized Multi-Link element");
		qdf_mem_free(rebuilt);
		return;
	}

	if (rebuilt_len != caps->mlo_span) {
		pe_err("Re-fragmented Multi-Link element length %zu != original %zu, not writing back",
		       rebuilt_len, caps->mlo_span);
		qdf_mem_free(rebuilt);
		return;
	}

	qdf_mem_copy((uint8_t *)caps->mlo_ie, rebuilt, rebuilt_len);
	qdf_mem_free(rebuilt);
}

QDF_STATUS
lim_desymmetrize_assocreq_mlo_persta_nss(struct wlan_objmgr_vdev *vdev,
					 struct wlan_assocreq_phy_caps *caps)
{
	uint8_t pidx;
	struct mlo_link_info *ml_link_info;
	bool persta_patched = false;

	if (!vdev->mlo_dev_ctx)
		return QDF_STATUS_E_INVAL;

	/*
	 * Each partner link's Per-STA Profile caps -> that link's own NSS,
	 * matched by link_id via the MLO manager. Unlike caps->caps above,
	 * caps->persta[]'s pointers are into caps->mlo_payload (a defragmented
	 * copy of the Multi-Link element), not into buf -- so if any persta
	 * entry was actually patched, the Multi-Link element has to be
	 * re-fragmented and written back into buf at caps->mlo_ie afterward.
	 */
	for (pidx = 0; pidx < caps->num_persta; pidx++) {
		ml_link_info = mlo_mgr_get_ap_link_by_link_id(
				vdev->mlo_dev_ctx,
				caps->persta[pidx].link_id);
		if (!ml_link_info)
			continue;

		lim_update_assocreq_caps_for_nss(&caps->persta[pidx].caps,
						 ml_link_info->cnx_tx_nss,
						 ml_link_info->cnx_rx_nss);
		persta_patched = true;
	}

	if (persta_patched)
		lim_rebuild_mlo_ie_in_place(caps);

	return QDF_STATUS_SUCCESS;
}

void lim_mlo_roam_peer_disconn_del(struct wlan_objmgr_vdev *vdev)
{
	struct wlan_objmgr_peer *peer;
	struct wlan_objmgr_psoc *psoc;
	QDF_STATUS status = QDF_STATUS_SUCCESS;
	struct qdf_mac_addr bssid;

	if (!vdev) {
		pe_err("vdev is null");
		return;
	}

	psoc = wlan_vdev_get_psoc(vdev);
	if (!psoc) {
		pe_err("psoc is null");
		return;
	}

	status = wlan_vdev_get_bss_peer_mac(vdev, &bssid);
	if (QDF_IS_STATUS_ERROR(status)) {
		pe_debug("vdev id %d : failed to get bssid",
			 wlan_vdev_get_id(vdev));
		return;
	}

	peer = wlan_objmgr_get_peer_by_mac(psoc,
					   bssid.bytes,
					   WLAN_LEGACY_MAC_ID);
	if (!peer) {
		pe_err("peer is null");
		return;
	}

	if (wlan_peer_mlme_flag_ext_get(peer, WLAN_PEER_FEXT_MLO)) {
		pe_debug("vdev id %d disconn del peer", wlan_vdev_get_id(vdev));
		wlan_mlo_partner_peer_disconnect_notify(peer);
		wlan_mlo_link_peer_delete(peer);
	}

	wlan_objmgr_peer_release_ref(peer, WLAN_LEGACY_MAC_ID);
}

void lim_mlo_cleanup_partner_peer(struct wlan_objmgr_peer *peer)
{
	struct mac_context *mac_ctx;
	uint16_t aid;
	tpDphHashNode sta_ds;
	struct pe_session *pe_session;
	tpSirAssocReq tmp_assoc_req;
	struct wlan_objmgr_vdev *vdev;

	mac_ctx = cds_get_context(QDF_MODULE_ID_PE);
	if (!mac_ctx) {
		pe_err("mac ctx is null");
		return;
	}

	vdev = wlan_peer_get_vdev(peer);
	if (!vdev) {
		pe_err("vdev is null");
		return;
	}

	pe_session = pe_find_session_by_vdev_id(
			mac_ctx, vdev->vdev_objmgr.vdev_id);
	if (!pe_session) {
		pe_err("pe session is null");
		return;
	}

	sta_ds = dph_lookup_hash_entry(mac_ctx, peer->macaddr, &aid,
				       &pe_session->dph.dphHashTable);

	if (!sta_ds) {
		pe_err("sta ds is null");
		return;
	}

	lim_cleanup_rx_path(mac_ctx, sta_ds, pe_session, true);

	if (pe_session->parsedAssocReq) {
		tmp_assoc_req = pe_session->parsedAssocReq[sta_ds->assocId];
		if (tmp_assoc_req) {
			lim_free_assoc_req_frm_buf(tmp_assoc_req);
			qdf_mem_free(tmp_assoc_req);
			tmp_assoc_req = NULL;
		}

		pe_session->parsedAssocReq[sta_ds->assocId] = NULL;
	}
}

void lim_mlo_set_mld_mac_peer(tpDphHashNode sta_ds,
			      uint8_t peer_mld_addr[QDF_MAC_ADDR_SIZE])
{
	WLAN_ADDR_COPY(sta_ds->mld_addr, peer_mld_addr);
}

bool lim_is_mlo_conn(struct pe_session *session, tpDphHashNode sta_ds)
{
	bool mlo_conn = false;

	if (!sta_ds) {
		pe_err("sta ds is null");
		return mlo_conn;
	}

	if (!session) {
		pe_err("session is null");
		return mlo_conn;
	}

	if (wlan_vdev_mlme_is_mlo_vdev(session->vdev) &&
	    !qdf_is_macaddr_zero((struct qdf_mac_addr *)sta_ds->mld_addr))
		mlo_conn = true;

	return mlo_conn;
}

void lim_set_mlo_recv_assoc(tpDphHashNode sta_ds, bool mlo_recv_assoc_frm)
{
	if (!sta_ds) {
		pe_err("sta ds is null");
		return;
	}

	sta_ds->recv_assoc_frm = mlo_recv_assoc_frm;
}

bool lim_is_mlo_recv_assoc(tpDphHashNode sta_ds)
{
	if (!sta_ds) {
		pe_err("sta ds is null");
		return false;
	}

	return sta_ds->recv_assoc_frm;
}

#ifdef WLAN_FEATURE_MULTI_LINK_SAP
/**
 * lim_mlo_sap_vdev_get_link_id () - get link from vdev for mlo sap
 * @vdev: pointer to vdev
 *
 * Return: link id
 */
static inline uint8_t
lim_mlo_sap_vdev_get_link_id(struct wlan_objmgr_vdev *vdev)
{
	return wlan_vdev_get_link_id(vdev);
}

/**
 * wlan_mlo_peer_initialize_eml_info () - Set eml info for ml peer context
 * @link_peer: pointer to link peer
 * @eml_info: eml capability info
 *
 * Return: None
 */
static void
wlan_mlo_peer_initialize_eml_info(struct wlan_objmgr_peer *link_peer,
				  struct wlan_mlo_eml_cap *eml_info)
{
	if (!wlan_vdev_mlme_is_ap(wlan_peer_get_vdev(link_peer)))
		return;

	if (wlan_peer_mlme_is_assoc_peer(link_peer) &&
	    eml_info && link_peer->mlo_peer_ctx)
		qdf_mem_copy(&link_peer->mlo_peer_ctx->mlpeer_emlcap,
			     eml_info,
			     sizeof(struct wlan_mlo_eml_cap));
}

/**
 * wlan_mlo_peer_initialize_mld_info () - Set mld info for ml peer context
 * @link_peer: pointer to link peer
 * @mld_info: mld capability and operation info
 *
 * Return: None
 */
static void
wlan_mlo_peer_initialize_mld_info(struct wlan_objmgr_peer *link_peer,
				  struct wlan_mlo_mld_cap *mld_info)
{
	if (!wlan_vdev_mlme_is_ap(wlan_peer_get_vdev(link_peer)))
		return;

	if (wlan_peer_mlme_is_assoc_peer(link_peer) &&
	    mld_info && link_peer->mlo_peer_ctx)
		qdf_mem_copy(&link_peer->mlo_peer_ctx->mlpeer_mldcap,
			     mld_info,
			     sizeof(struct wlan_mlo_eml_cap));
}

#else
static inline uint8_t
lim_mlo_sap_vdev_get_link_id(struct wlan_objmgr_vdev *vdev)
{
	return 0;
}

static void
wlan_mlo_peer_initialize_eml_info(struct wlan_objmgr_peer *link_peer,
				  struct wlan_mlo_eml_cap *eml_info)
{
}

static void
wlan_mlo_peer_initialize_mld_info(struct wlan_objmgr_peer *link_peer,
				  struct wlan_mlo_mld_cap *mld_info)
{
}

#endif

QDF_STATUS lim_mlo_proc_assoc_req_frm(struct wlan_objmgr_vdev *vdev,
				      struct wlan_mlo_peer_context *ml_peer,
				      struct qdf_mac_addr *link_addr,
				      qdf_nbuf_t buf)
{
	struct mac_context *mac_ctx;
	struct pe_session *session;
	tSirMacAddr sa;
	uint8_t sub_type;
	uint32_t frame_len;
	uint8_t *frm_body;
	tpSirMacMgmtHdr pHdr;
	tSirMacFrameCtl fc;
	tpSirAssocReq assoc_req;
	QDF_STATUS status;
	qdf_size_t link_frame_len = 0;
	struct qdf_mac_addr link_bssid;
	uint8_t link_id = 0;

	if (!vdev) {
		pe_err("vdev is null");
		return QDF_STATUS_E_INVAL;
	}

	if (!ml_peer) {
		pe_err("ml_peer is null");
		return QDF_STATUS_E_INVAL;
	}

	if (!link_addr) {
		pe_err("link addr is null");
		return QDF_STATUS_E_INVAL;
	}

	if (!buf) {
		pe_err("assoq req buf is null");
		return QDF_STATUS_E_INVAL;
	}

	mac_ctx = cds_get_context(QDF_MODULE_ID_PE);
	if (!mac_ctx) {
		pe_err("mac ctx is null");
		return QDF_STATUS_E_INVAL;
	}

	session = pe_find_session_by_vdev_id(
			mac_ctx, vdev->vdev_objmgr.vdev_id);
	if (!session) {
		pe_err("session is NULL");
		return QDF_STATUS_E_INVAL;
	}

	if (qdf_nbuf_len(buf) <= sizeof(*pHdr)) {
		pe_err("invalid buf");
		return QDF_STATUS_E_INVAL;
	}

	frame_len = qdf_nbuf_len(buf) - sizeof(*pHdr);
	frm_body = qdf_nbuf_data(buf) + sizeof(*pHdr);
	pHdr = (tpSirMacMgmtHdr)qdf_nbuf_data(buf);
	fc = pHdr->fc;

	if (fc.type == WLAN_FC0_TYPE_MGMT) {
		if (fc.subType == SIR_MAC_MGMT_ASSOC_REQ) {
			sub_type = LIM_ASSOC;
		} else if (fc.subType == SIR_MAC_MGMT_REASSOC_REQ) {
			sub_type = LIM_REASSOC;
		} else {
			pe_err("invalid mgt_type %d, sub_type %d",
			       fc.type, fc.subType);
			return QDF_STATUS_E_INVAL;
		}
	} else {
		pe_err("invalid mgt_type %d, sub_type %d",
		       fc.type, fc.subType);
		return QDF_STATUS_E_INVAL;
	}

	qdf_mem_copy(sa, link_addr->bytes, QDF_MAC_ADDR_SIZE);
	status = lim_check_assoc_req(mac_ctx, sub_type, sa, session);
	if (QDF_IS_STATUS_ERROR(status))
		return status;

	/* Allocate memory for the Assoc Request frame */
	assoc_req = qdf_mem_malloc(sizeof(*assoc_req));
	if (!assoc_req)
		return QDF_STATUS_E_NOMEM;

	assoc_req->assoc_req_buf = qdf_nbuf_copy(buf);
	if (!assoc_req->assoc_req_buf) {
		pe_err("partner link assoc request buf clone failed");
		qdf_mem_free(assoc_req);
		return QDF_STATUS_E_NOMEM;
	}
	link_id = lim_mlo_sap_vdev_get_link_id(vdev);
	qdf_copy_macaddr(&link_bssid, (struct qdf_mac_addr *)session->bssId);
	status = util_gen_link_assoc_req(
				frm_body, frame_len, sub_type == LIM_REASSOC,
				link_id,
				link_bssid,
				qdf_nbuf_data(assoc_req->assoc_req_buf),
				qdf_nbuf_len(assoc_req->assoc_req_buf),
				&link_frame_len);
	if (QDF_IS_STATUS_ERROR(status)) {
		pe_warn("Partner Assoc Req frame gen error. source addr:"
			QDF_MAC_ADDR_FMT, QDF_MAC_ADDR_REF(sa));
		lim_free_assoc_req_frm_buf(assoc_req);
		qdf_mem_free(assoc_req);
		return status;
	}

	qdf_nbuf_set_len(assoc_req->assoc_req_buf, link_frame_len);
	assoc_req->assocReqFrame = qdf_nbuf_data(assoc_req->assoc_req_buf) +
				   sizeof(*pHdr);
	assoc_req->assocReqFrameLength = link_frame_len - sizeof(*pHdr);

	qdf_copy_macaddr((struct qdf_mac_addr *)assoc_req->mld_mac,
			 &ml_peer->peer_mld_addr);
	status = lim_proc_assoc_req_frm_cmn(mac_ctx, sub_type, session, sa,
					    assoc_req, ml_peer->assoc_id);
	if (QDF_IS_STATUS_ERROR(status)) {
		lim_free_assoc_req_frm_buf(assoc_req);
		qdf_mem_free(assoc_req);
	}

	return status;
}

void lim_mlo_ap_sta_assoc_suc(struct wlan_objmgr_peer *peer)
{
	struct mac_context *mac;
	tpDphHashNode sta;
	struct pe_session *pe_session;
	struct wlan_objmgr_vdev *vdev;
	uint16_t aid = 0;

	mac = cds_get_context(QDF_MODULE_ID_PE);
	if (!mac) {
		pe_err("mac ctx is null");
		return;
	}
	if (!peer) {
		pe_err("peer is null");
		return;
	}
	vdev = wlan_peer_get_vdev(peer);

	pe_session = pe_find_session_by_vdev_id(
			mac, vdev->vdev_objmgr.vdev_id);

	if (!pe_session) {
		pe_err("pe_session is NULL");
		return;
	}
	sta = dph_lookup_hash_entry(mac, peer->macaddr, &aid,
				    &pe_session->dph.dphHashTable);
	if (!sta) {
		pe_err("sta ds is null");
		return;
	}
	if (lim_send_mlm_assoc_ind(mac, sta, pe_session) != QDF_STATUS_SUCCESS)
		lim_reject_association(mac, sta->staAddr,
				       sta->mlmStaContext.subType,
				       true, sta->mlmStaContext.authType,
				       sta->assocId, true,
				       STATUS_UNSPECIFIED_FAILURE,
				       pe_session);
}

QDF_STATUS lim_mlo_get_cb_mode_for_freq(uint8_t vdev_id, qdf_freq_t freq,
					uint8_t *cb_mode)
{
	struct mac_context *mac;
	struct pe_session *pe_session;

	mac = cds_get_context(QDF_MODULE_ID_PE);
	if (!mac) {
		pe_err("mac ctx is null");
		return QDF_STATUS_E_INVAL;
	}

	pe_session = pe_find_session_by_vdev_id(mac, vdev_id);

	if (!pe_session) {
		pe_err("pe_session is NULL");
		return QDF_STATUS_E_INVAL;
	}

	*cb_mode = lim_get_cb_mode_for_freq(mac, pe_session, freq);

	return QDF_STATUS_SUCCESS;
}

void lim_ap_mlo_sta_peer_ind(struct mac_context *mac,
			     struct pe_session *pe_session,
			     tpDphHashNode sta,
			     bool add_sta_rsp_status)
{
	tpSirAssocReq assoc_req;
	struct wlan_mlo_peer_context *ml_peer;
	struct wlan_objmgr_peer *peer;
	struct mlo_partner_info info;
	struct mlo_link_info *linfo;

	if (!sta) {
		pe_err("sta ds is null");
		return;
	}
	if (add_sta_rsp_status) {
		peer = wlan_objmgr_get_peer_by_mac(mac->psoc,
						   sta->staAddr,
						   WLAN_LEGACY_MAC_ID);
		if (!peer) {
			pe_err("peer is null");
			return;
		}

		if (lim_is_mlo_recv_assoc(sta)) {
			assoc_req = pe_session->parsedAssocReq[sta->assocId];
			if (assoc_req->mlo_info.num_partner_links <
			    QDF_ARRAY_SIZE(
				assoc_req->mlo_info.partner_link_info)) {
				qdf_mem_copy(&info, &assoc_req->mlo_info,
					     sizeof(info));
				linfo =
				&info.partner_link_info[info.num_partner_links];
				linfo->link_id = wlan_vdev_get_link_id(
							pe_session->vdev);
				qdf_mem_copy(linfo->link_addr.bytes,
					     sta->staAddr, QDF_MAC_ADDR_SIZE);

				/* Mlo mgr needs all link info including
				 * the assoc peer. Increase it for assoc link.
				 */
				info.num_partner_links++;

				wlan_mlo_peer_create(pe_session->vdev, peer,
						     &info,
						     assoc_req->assoc_req_buf,
						     sta->assocId);
				/* update eml info for mld peer */
				wlan_mlo_peer_initialize_eml_info(peer,
								  &sta->eml_info);

				wlan_mlo_peer_initialize_mld_info(peer,
								  &sta->mld_info);
			} else {
				pe_err("invalid partner link number %d",
				       assoc_req->mlo_info.num_partner_links);
			}
		} else {
			ml_peer = wlan_mlo_get_mlpeer_by_aid(
					pe_session->vdev->mlo_dev_ctx,
					sta->assocId);
			if (ml_peer)
				wlan_mlo_link_peer_attach(ml_peer, peer, NULL);
		}
		wlan_objmgr_peer_release_ref(peer, WLAN_LEGACY_MAC_ID);
	} else {
		if (!lim_is_mlo_recv_assoc(sta)) {
			ml_peer = wlan_mlo_get_mlpeer_by_aid(
					pe_session->vdev->mlo_dev_ctx,
					sta->assocId);
			if (ml_peer)
				wlan_mlo_partner_peer_create_failed_notify(
								ml_peer);
		}
	}
}

bool lim_mlo_partner_auth_type(struct pe_session *session,
			       uint16_t partner_peer_idx,
			       tAniAuthType *auth_type)
{
	bool status = false;
	struct pe_session *assoc_link_session = NULL;

	tpDphHashNode sta_ds = NULL;

	lim_mlo_get_assoc_link_session_sta_ds(session, partner_peer_idx,
					      &assoc_link_session, &sta_ds);

	if (sta_ds) {
		*auth_type = sta_ds->mlmStaContext.authType;
		status = true;
	} else {
		pe_err("sta ds is null");
	}

	return status;
}

void lim_mlo_ap_sta_assoc_fail(struct wlan_objmgr_peer *peer)
{
	struct mac_context *mac;
	struct wlan_objmgr_vdev *vdev;
	tpDphHashNode sta;
	struct pe_session *pe_session;
	uint16_t aid = 0;

	mac = cds_get_context(QDF_MODULE_ID_PE);
	if (!mac) {
		pe_err("mac ctx is null");
		return;
	}
	if (!peer) {
		pe_err("peer is null");
		return;
	}
	vdev = wlan_peer_get_vdev(peer);
	if (!vdev) {
		pe_err("vdev is null");
		return;
	}
	pe_session = pe_find_session_by_vdev_id(
			mac, vdev->vdev_objmgr.vdev_id);

	if (!pe_session) {
		pe_err("pe_session is NULL");
		return;
	}
	sta = dph_lookup_hash_entry(mac, peer->macaddr, &aid,
				    &pe_session->dph.dphHashTable);
	if (!sta) {
		pe_err("sta ds is null");
		return;
	}
	lim_reject_association(mac, sta->staAddr,
			       sta->mlmStaContext.subType,
			       true, sta->mlmStaContext.authType,
			       sta->assocId, true,
			       STATUS_UNSPECIFIED_FAILURE,
			       pe_session);
}

void lim_mlo_delete_link_peer(struct pe_session *pe_session,
			      tpDphHashNode sta_ds)
{
	struct wlan_objmgr_peer *peer;
	struct mac_context *mac;

	mac = cds_get_context(QDF_MODULE_ID_PE);
	if (!mac) {
		pe_err("mac ctx is null");
		return;
	}
	if (!pe_session) {
		pe_err("pe session is null");
		return;
	}
	if (!sta_ds) {
		pe_err("sta ds is null");
		return;
	}
	if (!lim_is_mlo_conn(pe_session, sta_ds))
		return;

	peer = wlan_objmgr_get_peer_by_mac(mac->psoc,
					   sta_ds->staAddr,
					   WLAN_LEGACY_MAC_ID);
	if (!peer) {
		pe_err("peer is null");
		return;
	}

	wlan_mlo_link_peer_delete(peer);

	wlan_objmgr_peer_release_ref(peer, WLAN_LEGACY_MAC_ID);
}

QDF_STATUS lim_mlo_link_add_fetch_nss(uint8_t vdev_id,
				      struct scan_cache_entry *scan_entry,
				      uint8_t *tx_nss, uint8_t *rx_nss)
{
	bool use_cur_mode;
	uint32_t bss_len;
	qdf_freq_t freq;
	QDF_STATUS st;
	uint8_t hw_tx_nss, hw_rx_nss;
	uint8_t vdev_tx_nss, vdev_rx_nss;
	uint8_t self_tx_nss, self_rx_nss;
	struct mac_context *mac;
	struct wlan_objmgr_vdev *vdev;
	struct bss_description *bss_desc;
	struct sir_dot11f_nss_info nss_ies = {0};
	struct action_oui_search_attr attr = {0};
	uint8_t tx_nss_oui, rx_nss_oui;

	mac = cds_get_context(QDF_MODULE_ID_PE);
	if (!mac) {
		pe_debug("MAC ctx NULL");
		return QDF_STATUS_E_NULL_VALUE;
	}

	vdev = wlan_objmgr_get_vdev_by_id_from_psoc(mac->psoc, vdev_id,
						    WLAN_LEGACY_MAC_ID);
	if (!vdev) {
		pe_debug("Failed to get vdev %d", vdev_id);
		return QDF_STATUS_E_NULL_VALUE;
	}

	freq = scan_entry->channel.chan_freq;

	st = mlme_get_vdev_nss_by_freq_from_dyn(vdev, freq,
						&vdev_tx_nss, &vdev_rx_nss);
	if (QDF_IS_STATUS_ERROR(st)) {
		pe_debug("Failed to fetch nss %d", st);
		goto end;
	}

	st = wlan_mlme_cfg_get_prefer_curr_hw_mode_nss(mac->psoc,
						       &use_cur_mode);
	if (QDF_IS_STATUS_ERROR(st)) {
		pe_debug("Failed to get INI config from MLME %d", st);
		goto end;
	}

	if (use_cur_mode) {
		st = policy_mgr_curr_hwmode_fetch_chains_for_freq(mac->psoc,
								  freq,
								  &hw_tx_nss,
								  &hw_rx_nss);
		if (QDF_IS_STATUS_ERROR(st)) {
			pe_debug("Failed to get curr HW mode SS %d", st);
			goto end;
		}

		self_tx_nss = QDF_MIN(vdev_tx_nss, hw_tx_nss);
		self_rx_nss = QDF_MIN(vdev_rx_nss, hw_rx_nss);
	} else {
		self_tx_nss = vdev_tx_nss;
		self_rx_nss = vdev_rx_nss;
	}

	bss_len = offsetof(struct bss_description, ieFields[0]) +
		  util_scan_entry_ie_len(scan_entry);
	bss_desc = qdf_mem_malloc(bss_len);
	if (!bss_desc) {
		st = QDF_STATUS_E_NOMEM;
		goto end;
	}

	st = wlan_fill_bss_desc_from_scan_entry(mac, bss_desc, scan_entry);
	if (QDF_IS_STATUS_ERROR(st)) {
		qdf_mem_free(bss_desc);
		pe_debug("Failed to fill BSS desc %d", st);
		goto end;
	}

	LIM_PARSE_MCS_IES_FOR_NSS(&nss_ies, &bss_desc->bcn_ies,
				  MLME_DOT11_MODE_11BE);
	*tx_nss = QDF_MIN(self_tx_nss, nss_ies.cap_rx_nss);
	*rx_nss = QDF_MIN(self_rx_nss, nss_ies.cap_tx_nss);
	tx_nss_oui = *tx_nss;
	rx_nss_oui = *rx_nss;
	/* Apply OUI-based NSS restrictions for MLO link add */
	attr.ie_data = (uint8_t *)&bss_desc->ieFields[0];
	attr.ie_length = wlan_get_ielen_from_bss_description(bss_desc);
	attr.mac_addr = bss_desc->bssId;

	wlan_mlme_determine_allowed_nss(mac->psoc, &attr,
					&tx_nss_oui, &rx_nss_oui);

	*tx_nss = QDF_MIN(*tx_nss, tx_nss_oui);
	*rx_nss = QDF_MIN(*rx_nss, rx_nss_oui);

	qdf_mem_free(bss_desc);
end:
	wlan_objmgr_vdev_release_ref(vdev, WLAN_LEGACY_MAC_ID);
	return st;
}

#if defined(SAP_MULTI_LINK_EMULATION)
QDF_STATUS lim_mlo_assoc_ind_upper_layer(struct mac_context *mac,
					 struct pe_session *pe_session,
					 struct mlo_partner_info *mlo_info)
{
	return QDF_STATUS_SUCCESS;
}
#else
QDF_STATUS lim_mlo_assoc_ind_upper_layer(struct mac_context *mac,
					 struct pe_session *pe_session,
					 struct mlo_partner_info *mlo_info)
{
	int link;
	uint8_t link_id;
	struct qdf_mac_addr *link_addr;
	struct pe_session *lk_session;
	tpDphHashNode sta;
	uint16_t aid;
	struct assoc_ind *sme_assoc_ind;
	struct scheduler_msg msg;
	tpLimMlmAssocInd lim_assoc_ind;
	QDF_STATUS status = QDF_STATUS_E_FAILURE;

	if (!mac) {
		pe_err("mac is NULL");
		return status;
	}

	if (!pe_session) {
		pe_err("pe_session is NULL");
		return status;
	}

	if (!mlo_info) {
		pe_err("mlo_info is NULL");
		return status;
	}

	status = QDF_STATUS_SUCCESS;
	for (link = 0; link < mlo_info->num_partner_links; link++) {
		link_id = mlo_info->partner_link_info[link].link_id;
		link_addr = &mlo_info->partner_link_info[link].link_addr;
		lk_session = pe_find_partner_session_by_link_id(pe_session,
								link_id);
		if (!lk_session) {
			pe_err("link_session is NULL");
			status = QDF_STATUS_E_FAILURE;
			break;
		}
		sta = dph_lookup_hash_entry(mac, link_addr->bytes, &aid,
					    &lk_session->dph.dphHashTable);
		if (!sta) {
			pe_err("sta_ds is NULL");
			status = QDF_STATUS_E_FAILURE;
			lim_mlo_release_vdev_ref(lk_session->vdev);
			break;
		}
		lim_assoc_ind = qdf_mem_malloc(sizeof(tLimMlmAssocInd));
		if (!lim_assoc_ind) {
			pe_err("lim assoc ind allocate error");
			qdf_mem_free(lk_session->parsedAssocReq[sta->assocId]);
			lk_session->parsedAssocReq[sta->assocId] = NULL;
			status = QDF_STATUS_E_FAILURE;
			lim_mlo_release_vdev_ref(lk_session->vdev);
			break;
		}

		if (!lim_fill_lim_assoc_ind_params(lim_assoc_ind, mac,
						   sta, lk_session)) {
			pe_err("lim assoc ind fill error");
			qdf_mem_free(lim_assoc_ind);
			qdf_mem_free(lk_session->parsedAssocReq[sta->assocId]);
			lk_session->parsedAssocReq[sta->assocId] = NULL;
			status = QDF_STATUS_E_FAILURE;
			lim_mlo_release_vdev_ref(lk_session->vdev);
			break;
		}
		sme_assoc_ind = qdf_mem_malloc(sizeof(struct assoc_ind));
		if (!sme_assoc_ind) {
			pe_err("sme assoc ind allocate error");
			qdf_mem_free(lim_assoc_ind);
			qdf_mem_free(lk_session->parsedAssocReq[sta->assocId]);
			lk_session->parsedAssocReq[sta->assocId] = NULL;
			status = QDF_STATUS_E_FAILURE;
			lim_mlo_release_vdev_ref(lk_session->vdev);
			break;
		}

		sme_assoc_ind->messageType = eWNI_SME_ASSOC_IND_UPPER_LAYER;
		lim_fill_sme_assoc_ind_params(mac, lim_assoc_ind, sme_assoc_ind,
					      lk_session, true);

		qdf_mem_zero(&msg, sizeof(struct scheduler_msg));
		msg.type = eWNI_SME_ASSOC_IND_UPPER_LAYER;
		msg.bodyptr = sme_assoc_ind;
		msg.bodyval = 0;
		sme_assoc_ind->reassocReq = sta->mlmStaContext.subType;
		sme_assoc_ind->timingMeasCap = sta->timingMeasCap;
		MTRACE(mac_trace_msg_tx(mac, lk_session->peSessionId,
					msg.type));
		lim_sys_process_mmh_msg_api(mac, &msg);

		qdf_mem_free(lim_assoc_ind);
		lim_free_assoc_req_frm_buf(
				lk_session->parsedAssocReq[sta->assocId]);
		qdf_mem_free(lk_session->parsedAssocReq[sta->assocId]);
		lk_session->parsedAssocReq[sta->assocId] = NULL;
		lim_mlo_release_vdev_ref(lk_session->vdev);
	}

	return status;
}
#endif

void lim_mlo_save_mlo_info(tpDphHashNode sta_ds,
			   struct mlo_partner_info *mlo_info)
{
	if (!sta_ds) {
		pe_err("sta ds is null");
		return;
	}

	qdf_mem_copy(&sta_ds->mlo_info, mlo_info, sizeof(sta_ds->mlo_info));
}

void lim_mlo_save_eml_info(tpDphHashNode sta_ds,
			   struct wlan_mlo_eml_cap *eml_info)
{
	sta_ds->eml_info = *eml_info;
}

QDF_STATUS lim_fill_complete_mlo_ie(struct pe_session *session,
				    uint16_t total_len, uint8_t *target)
{
	struct wlan_mlo_sta_profile *sta_prof;
	uint16_t mlo_ie_total_len;
	uint8_t *buf, *pbuf;
	uint16_t i;
	uint16_t consumed = 0;
	uint16_t index = 0;
	struct wlan_mlo_ie *mlo_ie;

	if (!session)
		return QDF_STATUS_E_INVAL;

	mlo_ie = &session->mlo_ie;
	if (total_len > WLAN_MAX_IE_LEN + MIN_IE_LEN)
		mlo_ie->data[TAG_LEN_POS] = WLAN_MAX_IE_LEN;
	else
		mlo_ie->data[TAG_LEN_POS] = total_len - MIN_IE_LEN;

	buf = qdf_mem_malloc(total_len);
	if (!buf)
		return QDF_STATUS_E_NOMEM;

	pbuf = buf;
	qdf_mem_copy(pbuf, mlo_ie->data, mlo_ie->num_data);
	pbuf += mlo_ie->num_data;

	for (i = 0; i < mlo_ie->num_sta_profile; i++) {
		sta_prof = &mlo_ie->sta_profile[i];
		qdf_mem_copy(pbuf, sta_prof->data, sta_prof->num_data);
		pbuf += sta_prof->num_data;
	}

	target[consumed++] = buf[index++];
	target[consumed++] = buf[index++];
	mlo_ie_total_len = pbuf - buf - MIN_IE_LEN;
	if (mlo_ie_total_len > total_len - MIN_IE_LEN) {
		pe_err("Invalid len: %u, %u", mlo_ie_total_len, total_len);
		qdf_mem_free(buf);
		return QDF_STATUS_E_INVAL;
	}

	for (i = 0; i < mlo_ie_total_len; i++) {
		if (i && (i % WLAN_MAX_IE_LEN) == 0) {
			/* add fragmentation IE and length */
			target[consumed++] = WLAN_ELEMID_FRAGMENT;
			if ((mlo_ie_total_len - i) > WLAN_MAX_IE_LEN)
				target[consumed++] = WLAN_MAX_IE_LEN;
			else
				target[consumed++] = mlo_ie_total_len - i;
		}
		target[consumed++] = buf[index++];
	}
	qdf_mem_free(buf);
	pe_debug("pack mlo ie %d bytes, expected to copy %d bytes",
		 consumed, total_len);
	qdf_trace_hex_dump(QDF_MODULE_ID_PE, QDF_TRACE_LEVEL_DEBUG,
			   target, consumed);

	return QDF_STATUS_SUCCESS;
}

uint16_t lim_caculate_mlo_ie_length(struct wlan_mlo_ie *mlo_ie)
{
	struct wlan_mlo_sta_profile *sta_prof;
	uint16_t total_len;
	uint16_t i, tmp;

	total_len = mlo_ie->num_data;
	for (i = 0; i < mlo_ie->num_sta_profile; i++) {
		sta_prof = &mlo_ie->sta_profile[i];
		total_len += sta_prof->num_data;
	}

	if (total_len > WLAN_MAX_IE_LEN + MIN_IE_LEN) {
		/* ML IE max length  WLAN_MAX_IE_LEN + MIN_IE_LEN */
		tmp = total_len - (WLAN_MAX_IE_LEN + MIN_IE_LEN);
		while (tmp > WLAN_MAX_IE_LEN) {
			/* add one flagmentation IE */
			total_len += MIN_IE_LEN;
			tmp -= WLAN_MAX_IE_LEN;
		}
		/* add one flagmentation IE */
		total_len += MIN_IE_LEN;
	}
	return total_len;
}

QDF_STATUS lim_store_mlo_ie_raw_info(uint8_t *ie, uint8_t *sta_prof_ie,
				     uint32_t total_len,
				     struct wlan_mlo_ie *mlo_ie)
{
	uint32_t i, frag_num = 0, sta_index;
	/* ml_ie_len = total_len - 2 * frag_num, does not include
	 * WLAN_ELEMID_FRAGMENT IE and LEN
	 */
	uint32_t ml_ie_len;
	uint32_t index, copied;
	uint8_t *pfrm;
	uint8_t *buf;
	struct wlan_mlo_sta_profile *sta_prof;
	uint8_t *sta_data;
	/* Per STA profile frag or not */
	bool frag = FALSE;

	if (!ie)
		return QDF_STATUS_E_INVAL;

	qdf_mem_zero(mlo_ie, sizeof(*mlo_ie));

	/* assume element ID + LEN + extension element ID + multi-link control +
	 * common info length always less than WLAN_MAX_IE_LEN
	 */
	mlo_ie->num_data = sta_prof_ie - ie;
	if (mlo_ie->num_data > WLAN_MLO_IE_COM_MAX_LEN) {
		mlo_ie->num_data = 0;
		return QDF_STATUS_E_INVAL;
	}
	qdf_mem_copy(mlo_ie->data, ie, mlo_ie->num_data);

	/* Count how many frag IE */
	pfrm = ie;
	ml_ie_len = pfrm[TAG_LEN_POS] + MIN_IE_LEN;
	while (ml_ie_len < total_len) {
		frag_num++;
		pfrm += MIN_IE_LEN + pfrm[TAG_LEN_POS];
		ml_ie_len += pfrm[TAG_LEN_POS] + MIN_IE_LEN;
	}
	ml_ie_len = total_len - frag_num * MIN_IE_LEN;

	pe_debug_rl("ml_ie_len: %d, total_len: %d, frag_num: %d", ml_ie_len,
		    total_len, frag_num);

	buf = qdf_mem_malloc(total_len);
	if (!buf)
		return QDF_STATUS_E_NOMEM;

	/* Copy the raw info and skip frag IE */
	index = 0;
	copied = 0;
	buf[index++] = ie[copied++];
	buf[index++] = ie[copied++];
	for (i = 0; i < ml_ie_len - MIN_IE_LEN; i++) {
		/* skip the frag IE */
		if (i && (i % WLAN_MAX_IE_LEN) == 0)
			copied += MIN_IE_LEN;
		buf[index++] = ie[copied++];
	}

	/* copy sta profile from buf, it has copied the common info */
	sta_index = 0;
	copied = mlo_ie->num_data;
	pfrm = buf + copied;
	while (copied < ml_ie_len && sta_index < WLAN_MLO_MAX_VDEVS &&
	       pfrm[ID_POS] == WLAN_ML_LINFO_SUBELEMID_PERSTAPROFILE) {
		sta_prof = &mlo_ie->sta_profile[sta_index];
		sta_data = sta_prof->data;
		index = 0;

		sta_data[index++] = buf[copied++];
		sta_data[index++] = buf[copied++];
		do {
			if (index + pfrm[TAG_LEN_POS] >
						WLAN_STA_PROFILE_MAX_LEN) {
				qdf_mem_free(buf);
				pe_debug("no enough buf to store sta prof");
				return QDF_STATUS_E_INVAL;
			}

			for (i = 0; i < pfrm[TAG_LEN_POS]; i++) {
				if (copied >= ml_ie_len) {
					pe_debug("Buf length exceeded, copied %d ml_ie_len %d",
						 copied, ml_ie_len);
					qdf_mem_free(buf);
					return QDF_STATUS_E_INVAL;
				}
				sta_data[index++] = buf[copied++];
			}
			sta_prof->num_data = index;

			if (copied < ml_ie_len &&
			    pfrm[TAG_LEN_POS] == WLAN_MAX_IE_LEN &&
			    pfrm[WLAN_MAX_IE_LEN + MIN_IE_LEN] ==
					WLAN_ML_LINFO_SUBELEMID_FRAGMENT) {
				frag = TRUE;
				/* skip sta profile frag IE */
				copied += MIN_IE_LEN;
			} else {
				frag = FALSE;
			}
			pfrm += pfrm[TAG_LEN_POS] + MIN_IE_LEN;
		} while (frag);
		pe_debug_rl("sta index: %d, sta_data len: %d, copied: %d",
			    sta_index, index, copied);
		sta_index++;
	}

	mlo_ie->num_sta_profile = sta_index;
	qdf_mem_free(buf);
	return QDF_STATUS_SUCCESS;
}

QDF_STATUS lim_add_frag_ie_for_sta_profile(uint8_t *data, uint16_t *len)
{
	uint16_t total_len;
	uint16_t tmp, i;
	uint8_t *buf;
	uint16_t consumed = 0;
	uint16_t index = 0;

	total_len = *len;
	buf = qdf_mem_malloc(total_len);
	if (!buf)
		return QDF_STATUS_E_NOMEM;

	qdf_mem_copy(buf, data, total_len);

	if (total_len > WLAN_MAX_IE_LEN + MIN_IE_LEN) {
		/* ML IE max length  WLAN_MAX_IE_LEN + MIN_IE_LEN */
		tmp = total_len - (WLAN_MAX_IE_LEN + MIN_IE_LEN);
		while (tmp > WLAN_MAX_IE_LEN) {
			/* add one flagmentation IE */
			total_len += MIN_IE_LEN;
			tmp -= WLAN_MAX_IE_LEN;
		}
		/* add one flagmentation IE */
		total_len += MIN_IE_LEN;
	}

	data[consumed++] = buf[index++];
	data[consumed++] = buf[index++];
	for (i = 0; i < (*len - MIN_IE_LEN); i++) {
		data[consumed++] = buf[index++];
		if (i && (i % WLAN_MAX_IE_LEN) == 0) {
			data[consumed++] = WLAN_ML_LINFO_SUBELEMID_FRAGMENT;
			if ((*len - MIN_IE_LEN - i) > WLAN_MAX_IE_LEN)
				data[consumed++] = WLAN_MAX_IE_LEN;
			else
				data[consumed++] = *len - MIN_IE_LEN - i;
		}
	}

	*len = total_len;
	qdf_mem_free(buf);

	return QDF_STATUS_SUCCESS;
}

uint16_t
lim_fill_assoc_req_mlo_ie(struct mac_context *mac_ctx,
			  struct pe_session *session,
			  tDot11fAssocRequest *frm)
{
	QDF_STATUS status;

	session->mlo_ie_total_len = 0;
	qdf_mem_zero(&session->mlo_ie, sizeof(session->mlo_ie));
	if ((wlan_vdev_mlme_get_opmode(session->vdev) == QDF_STA_MODE) &&
	    wlan_vdev_mlme_is_mlo_vdev(session->vdev)) {
		status =
			populate_dot11f_assoc_req_mlo_ie(mac_ctx, session, frm);
		if (QDF_IS_STATUS_SUCCESS(status))
			session->mlo_ie_total_len =
				lim_caculate_mlo_ie_length(&session->mlo_ie);
	}

	return session->mlo_ie_total_len;
}

uint16_t
lim_send_assoc_rsp_mgmt_frame_mlo(struct mac_context *mac_ctx,
				  struct pe_session *session,
				  tpDphHashNode sta,
				  tDot11fAssocResponse *frm)
{
	QDF_STATUS status;

	session->mlo_ie_total_len = 0;
	qdf_mem_zero(&session->mlo_ie, sizeof(session->mlo_ie));
	status = populate_dot11f_assoc_rsp_mlo_ie(mac_ctx, session, sta, frm);
	if (QDF_IS_STATUS_SUCCESS(status))
		session->mlo_ie_total_len =
				lim_caculate_mlo_ie_length(&session->mlo_ie);

	return session->mlo_ie_total_len;
}

uint16_t
lim_send_bcn_frame_mlo(struct mac_context *mac_ctx,
		       struct pe_session *session)
{
	QDF_STATUS status;

	session->mlo_ie_total_len = 0;
	qdf_mem_zero(&session->mlo_ie, sizeof(session->mlo_ie));
	status = populate_dot11f_bcn_mlo_ie(mac_ctx, session);
	if (QDF_IS_STATUS_SUCCESS(status))
		session->mlo_ie_total_len =
				lim_caculate_mlo_ie_length(&session->mlo_ie);

	return session->mlo_ie_total_len;
}

uint16_t
lim_send_probe_req_frame_mlo(struct mac_context *mac_ctx,
			     struct pe_session *session)
{
	QDF_STATUS status;

	session->mlo_ie_total_len = 0;
	qdf_mem_zero(&session->mlo_ie, sizeof(session->mlo_ie));
	status = populate_dot11f_probe_req_mlo_ie(mac_ctx, session);
	if (QDF_IS_STATUS_SUCCESS(status))
		session->mlo_ie_total_len =
				lim_caculate_mlo_ie_length(&session->mlo_ie);

	return session->mlo_ie_total_len;
}

uint16_t
lim_send_tdls_mgmt_frame_mlo(struct mac_context *mac_ctx,
			     struct pe_session *session)
{
	QDF_STATUS status;

	session->mlo_ie_total_len = 0;
	qdf_mem_zero(&session->mlo_ie, sizeof(session->mlo_ie));
	status = populate_dot11f_tdls_mgmt_mlo_ie(mac_ctx, session);
	if (QDF_IS_STATUS_SUCCESS(status))
		session->mlo_ie_total_len =
				lim_caculate_mlo_ie_length(&session->mlo_ie);

	return session->mlo_ie_total_len;
}

uint16_t
lim_get_frame_mlo_ie_len(struct pe_session *session)
{
	if (session)
		return session->mlo_ie_total_len;
	else
		return 0;
}

bool
lim_is_ml_peer_state_disconn(struct mac_context *mac_ctx,
			     struct pe_session *session,
			     uint8_t *mac_addr)
{
	struct wlan_objmgr_peer *peer;
	struct wlan_mlo_peer_context *ml_peer = NULL;
	bool is_ml_peer_disconn = false;

	peer = wlan_objmgr_get_peer_by_mac(mac_ctx->psoc, mac_addr,
					   WLAN_LEGACY_MAC_ID);

	if (!peer) {
		pe_err("peer is NULL");
		return is_ml_peer_disconn;
	}

	if ((session->opmode == QDF_STA_MODE) &&
	     wlan_vdev_mlme_is_mlo_vdev(session->vdev))
		ml_peer = peer->mlo_peer_ctx;

	if (!ml_peer) {
		pe_err("ML peer ctx not found");
		goto end;
	}

	if (QDF_IS_STATUS_SUCCESS(wlan_mlo_peer_is_disconnect_progress(ml_peer)))
		is_ml_peer_disconn = true;

end:
	wlan_objmgr_peer_release_ref(peer, WLAN_LEGACY_MAC_ID);
	return is_ml_peer_disconn;
}

bool lim_is_emlsr_band_supported(struct pe_session *session)
{
	uint8_t i;
	uint32_t freq;
	struct mlo_partner_info *partner_info;

	if (!session->lim_join_req) {
		/* Initial connection */
		partner_info = &session->ml_partner_info;
	} else {
		/* Roaming */
		partner_info = &session->lim_join_req->partner_info;
	}

	if (wlan_reg_is_24ghz_ch_freq(session->curr_op_freq))
		return false;

	for (i = 0; i < partner_info->num_partner_links; i++) {
		freq = partner_info->partner_link_info[i].chan_freq;
		if (wlan_reg_is_24ghz_ch_freq(freq))
			return false;
	}

	return true;
}

#ifdef WLAN_FEATURE_11BN_ECU
/**
 * lim_process_partner_link_ecu_in_beacon() - Process ECU for a partner link
 * @partner_session: PE session for the partner link
 * @frame: Complete beacon frame (with MAC header)
 * @frame_len: Length of the beacon frame
 * @link_id: Partner link ID
 *
 * Return: QDF_STATUS_SUCCESS if the UHR Parameters Update IE was found and
 *         parsed successfully, error code otherwise.
 */
static QDF_STATUS
lim_process_partner_link_ecu_in_beacon(struct pe_session *partner_session,
					uint8_t *frame, uint16_t frame_len,
					uint8_t link_id)
{
	uint8_t *link_frame;
	qdf_size_t link_frame_len = 0;
	struct qdf_mac_addr link_bssid;
	QDF_STATUS status;
	uint8_t *ie_start;
	uint8_t *ie_end;
	uint16_t hdr_len = sizeof(tSirMacMgmtHdr);

	if (!partner_session || !frame || frame_len <= hdr_len)
		return QDF_STATUS_E_INVAL;

	link_frame = qdf_mem_malloc(frame_len);
	if (!link_frame)
		return QDF_STATUS_E_NOMEM;

	qdf_copy_macaddr(&link_bssid,
			 (struct qdf_mac_addr *)partner_session->bssId);

	status = util_gen_link_beacon(frame + hdr_len,
				      frame_len - hdr_len,
				      link_id, link_bssid,
				      link_frame, frame_len,
				      &link_frame_len);
	if (QDF_IS_STATUS_ERROR(status)) {
		pe_debug("Failed to gen link beacon for link_id %d, status %d",
			 link_id, status);
		qdf_mem_free(link_frame);
		return status;
	}

	if (link_frame_len <= SIR_MAC_B_PR_SSID_OFFSET) {
		qdf_mem_free(link_frame);
		return QDF_STATUS_E_INVAL;
	}

	ie_start = link_frame + SIR_MAC_B_PR_SSID_OFFSET;
	ie_end = link_frame + link_frame_len;
	status = lim_process_ecu_in_beacon(ie_start, ie_end);

	qdf_mem_free(link_frame);
	return status;
}

void lim_check_and_process_ecu_in_beacon(struct pe_session *session,
					 tSchBeaconStruct *bcn_ptr,
					 uint8_t *frame,
					 uint16_t frame_len)
{
	uint8_t link_id;
	uint8_t ebpcc;
	uint8_t *ie_start;
	uint8_t *ie_end;
	uint8_t i;
	struct pe_session *partner_session;

	if (!session || !bcn_ptr || !frame || !frame_len)
		return;

	if (!mlo_is_mld_sta(session->vdev))
		return;

	if (!bcn_ptr->mlo_ie.mlo_ie_present)
		return;

	if (frame_len <= SIR_MAC_B_PR_SSID_OFFSET)
		return;

	ie_start = frame + SIR_MAC_B_PR_SSID_OFFSET;
	ie_end = frame + frame_len;

	/* Process ECU for the current (assoc) link */
	if (bcn_ptr->mlo_ie.mlo_ie.ecu_info.present) {
		link_id = wlan_vdev_get_link_id(session->vdev);
		ebpcc = bcn_ptr->mlo_ie.mlo_ie.ecu_info.param_change_count;

		if (lim_check_ecu_happens(session->vdev, link_id, ebpcc)) {
			pe_debug("ECU detected in beacon for link_id %d, ebpcc %d",
				 link_id, ebpcc);
			if (QDF_IS_STATUS_SUCCESS(
				lim_process_ecu_in_beacon(ie_start, ie_end)))
				mlo_set_ecu_ebpcc(session->vdev, link_id, ebpcc);
		}
	}

	/*
	 * Process ECU for partner links using per-STA ECU info already
	 * extracted from the BV-MLE per-STA profiles by sir_parse_ecu_info_from_ml_ie().
	 */
	for (i = 0; i < bcn_ptr->mlo_ie.mlo_ie.num_persta_ecu_info; i++) {
		if (!bcn_ptr->mlo_ie.mlo_ie.persta_ecu_info[i].ecu_info.present)
			continue;

		link_id = bcn_ptr->mlo_ie.mlo_ie.persta_ecu_info[i].link_id;
		ebpcc = bcn_ptr->mlo_ie.mlo_ie.persta_ecu_info[i].ecu_info.param_change_count;

		partner_session =
			pe_find_partner_session_by_link_id(session, link_id);
		if (!partner_session) {
			pe_debug("No partner session for link_id %d", link_id);
			continue;
		}

		if (lim_check_ecu_happens(partner_session->vdev,
					  link_id, ebpcc)) {
			pe_debug("ECU in per-STA profile for link_id %d, ebpcc %d",
				 link_id, ebpcc);
			/* Commit EBPCC only after successful processing */
			if (QDF_IS_STATUS_SUCCESS(
				lim_process_partner_link_ecu_in_beacon(
					partner_session, frame,
					frame_len, link_id)))
				mlo_set_ecu_ebpcc(partner_session->vdev,
						  link_id, ebpcc);
		}
		lim_mlo_release_vdev_ref(partner_session->vdev);
	}
}

void lim_handle_ecu_in_probe_rsp(struct pe_session *session,
				 struct wlan_objmgr_vdev *vdev,
				 uint8_t link_id, uint8_t ebpcc_cnt,
				 uint8_t *probe_ies, uint32_t probe_ies_len)
{
	if (!session) {
		pe_err("session is null");
		return;
	}

	if (!lim_check_ecu_happens(vdev, link_id, ebpcc_cnt))
		return;

	pe_debug("ECU detected for link_id %d, ebpcc %d", link_id, ebpcc_cnt);
	if (QDF_IS_STATUS_SUCCESS(
		lim_process_ecu_in_beacon(probe_ies, probe_ies + probe_ies_len)))
		mlo_set_ecu_ebpcc(vdev, link_id, ebpcc_cnt);
}
#endif /* WLAN_FEATURE_11BN */
