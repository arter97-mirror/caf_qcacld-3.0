/*
 * Copyright (c) 2011-2021 The Linux Foundation. All rights reserved.
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 *
 * Permission to use, copy, modify, and/or distribute this software for
 * any purpose with or without fee is hereby granted, provided that the
 * above copyright notice and this permission notice appear in all
 * copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL
 * WARRANTIES WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE
 * AUTHOR BE LIABLE FOR ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL
 * DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR
 * PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER
 * TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR
 * PERFORMANCE OF THIS SOFTWARE.
 */

/*
 *
 * This file lim_process_probe_rsp_frame.cc contains the code
 * for processing Probe Response Frame.
 * Author:        Chandra Modumudi
 * Date:          03/01/02
 * History:-
 * Date           Modified by    Modification Information
 * --------------------------------------------------------------------
 *
 */

#include "wni_api.h"
#include "wni_cfg.h"
#include "ani_global.h"
#include "sch_api.h"
#include "utils_api.h"
#include "lim_api.h"
#include "lim_types.h"
#include "lim_utils.h"
#include "lim_assoc_utils.h"
#include "lim_prop_exts_utils.h"
#include "lim_ser_des_utils.h"
#include "lim_send_messages.h"
#include "lim_mlo.h"
#include "wlan_mlo_mgr_sta.h"
#include "parser_api.h"
#include <wlan_mlme_api.h>
#include "wlan_scan_utils_api.h"

/**
 * lim_validate_ie_information_in_probe_rsp_frame () - validates ie
 * information in probe response.
 * @mac_ctx: mac context
 * @pRxPacketInfo: Rx packet info
 *
 * Return: 0 on success, one on failure
 */
static QDF_STATUS
lim_validate_ie_information_in_probe_rsp_frame(struct mac_context *mac_ctx,
				uint8_t *pRxPacketInfo)
{
	QDF_STATUS status = QDF_STATUS_SUCCESS;
	uint8_t *pframe;
	uint32_t nframe;
	uint32_t missing_rsn_bytes;

	/*
	 * Validate a Probe response frame for malformed frame.
	 * If the frame is malformed then do not consider as it
	 * may cause problem fetching wrong IE values
	 */

	if (WMA_GET_RX_PAYLOAD_LEN(pRxPacketInfo) <
		(SIR_MAC_B_PR_SSID_OFFSET + SIR_MAC_MIN_IE_LEN))
		return QDF_STATUS_E_FAILURE;

	pframe = WMA_GET_RX_MPDU_DATA(pRxPacketInfo);
	nframe = WMA_GET_RX_PAYLOAD_LEN(pRxPacketInfo);
	missing_rsn_bytes = 0;

	status = sir_validate_and_rectify_ies(mac_ctx,
			pframe, nframe, &missing_rsn_bytes);

	if (status == QDF_STATUS_SUCCESS)
		WMA_GET_RX_MPDU_LEN(pRxPacketInfo) += missing_rsn_bytes;

	return status;
}

/**
 * lim_process_updated_ies_in_probe_rsp() -  process IEs of probe rsp frame
 * @mac_ctx: pointer to global mac context
 * @session_entry: pointer to pe session
 * @probe_rsp: pointer to structure tSirProbeRespBeacon
 *
 * Return: void
 */
static void
lim_process_updated_ies_in_probe_rsp(struct mac_context *mac_ctx,
				     struct pe_session *session_entry,
				     tSirProbeRespBeacon *probe_rsp)
{
	bool qos_enabled;
	bool wme_enabled;
	tpDphHashNode sta_ds;
	QDF_STATUS status;
	struct sir_dot11f_nss_info nss_ies;

	if (session_entry->limMlmState != eLIM_MLM_LINK_ESTABLISHED_STATE)
		return;
	/*
	 * Now Process EDCA Parameters, if EDCAParamSet
	 * count is different.
	 * -- While processing beacons in link established
	 * state if it is determined that
	 * QoS Info IE has a different count for EDCA Params,
	 * and EDCA IE is not present in beacon,
	 * then probe req is sent out to get the EDCA params.
	 */
	sta_ds = dph_get_hash_entry(mac_ctx, DPH_STA_HASH_INDEX_PEER,
				    &session_entry->dph.dphHashTable);

	limGetQosMode(session_entry, &qos_enabled);
	limGetWmeMode(session_entry, &wme_enabled);
	pe_debug("Vdev_id: %d mac: "QDF_MAC_ADDR_FMT" wmeEdcaPresent: %d wme_enabled: %d edcaPresent: %d, qos_enabled: %d edcaParams.qosInfo.count: %d schObject.gLimEdcaParamSetCount: %d",
		 session_entry->vdev_id,
		 QDF_MAC_ADDR_REF(session_entry->bssId),
		 probe_rsp->wmeEdcaPresent, wme_enabled,
		 probe_rsp->edcaPresent, qos_enabled,
		 probe_rsp->edcaParams.qosInfo.count,
		 session_entry->gLimEdcaParamSetCount);

	if (((probe_rsp->wmeEdcaPresent && wme_enabled) ||
	     (probe_rsp->edcaPresent && qos_enabled)) &&
	    (probe_rsp->edcaParams.qosInfo.count !=
	     session_entry->gLimEdcaParamSetCount)) {
		status = sch_beacon_edca_process(mac_ctx,
						 &probe_rsp->edcaParams,
						 session_entry);
		if (QDF_IS_STATUS_ERROR(status)) {
			pe_err("EDCA param process error");
		} else if (sta_ds) {
			qdf_mem_copy(&sta_ds->qos.peer_edca_params,
				     &probe_rsp->edcaParams,
				     sizeof(probe_rsp->edcaParams));
			/*
			 * If needed, downgrade the
			 * EDCA parameters
			 */
			lim_set_active_edca_params(mac_ctx,
						   session_entry->gLimEdcaParams,
						   session_entry);
			lim_send_edca_params(mac_ctx,
					     session_entry->gLimEdcaParamsActive,
					     session_entry->vdev_id, false);
			sch_qos_concurrency_update();
		} else {
			pe_err("SelfEntry missing in Hash");
		}
	}
	if (session_entry->fWaitForProbeRsp) {
		pe_warn("Check probe resp for caps change");
		lim_detect_change_in_ap_capabilities(mac_ctx, probe_rsp,
						     session_entry, false);
	}

	if (!sta_ds) {
		pe_err_rl("vdev %d: peer entry not found for " QDF_MAC_ADDR_FMT,
			  session_entry->vdev_id,
			  QDF_MAC_ADDR_REF(session_entry->bssId));
		return;
	}

	LIM_PARSE_MCS_IES_FOR_NSS(&nss_ies, probe_rsp,
				  session_entry->dot11mode);
	lim_update_nss(mac_ctx, sta_ds, nss_ies.op_rx_nss, session_entry);
}

void lim_process_gen_probe_rsp_frame(struct mac_context *mac_ctx,
				     struct pe_session *session_entry,
				     uint8_t *bcn_probe, uint32_t len)
{
	tSirProbeRespBeacon *probe_rsp;
	struct wlan_frame_hdr *header;
	QDF_STATUS status;

	if (!bcn_probe || len < sizeof(struct wlan_frame_hdr)) {
		pe_err("bcn_probe is null or invalid len %d", len);
		return;
	}

	if (!session_entry) {
		pe_err("session_entry is NULL");
		return;
	}

	probe_rsp = qdf_mem_malloc(sizeof(tSirProbeRespBeacon));
	if (!probe_rsp)
		return;

	header = (struct wlan_frame_hdr *)(bcn_probe);
	pe_debug("Generate Probe Resp for cu (len %d): " QDF_MAC_ADDR_FMT,
		 len, QDF_MAC_ADDR_REF(header->i_addr3));

	QDF_TRACE_HEX_DUMP(QDF_MODULE_ID_PE, QDF_TRACE_LEVEL_DEBUG,
			   bcn_probe, len);

	bcn_probe = (uint8_t *)(bcn_probe + sizeof(*header));
	len -= sizeof(*header);

	status = sir_convert_probe_frame2_struct(mac_ctx,
						 bcn_probe, len, probe_rsp);
	if (QDF_IS_STATUS_ERROR(status) || !probe_rsp->ssidPresent) {
		pe_debug("Parse error ProbeResponse, length=%d", len);
		qdf_mem_free(probe_rsp);
		return;
	}

	lim_process_updated_ies_in_probe_rsp(mac_ctx, session_entry, probe_rsp);
	qdf_mem_free(probe_rsp);
}

#ifdef WLAN_FEATURE_11BE_MLO
static QDF_STATUS
lim_update_mlo_mgr_prb_info(struct mac_context *mac_ctx,
			    struct pe_session *session_entry,
			    struct qdf_mac_addr *mac_addr,
			    tpSirProbeRespBeacon probe_rsp,
			    uint8_t *probe_rsp_frm,
			    uint32_t probe_rsp_len,
			    int8_t rssi,
			    uint8_t snr,
			    uint32_t tsf_delta)
{
	QDF_STATUS status;
	struct mlo_link_info *link_info;

	if (!(session_entry->lim_join_req &&
	      session_entry->lim_join_req->is_ml_probe_req_sent))
		return QDF_STATUS_SUCCESS;

	status = lim_add_bcn_probe(mac_ctx->pdev, probe_rsp_frm, probe_rsp_len,
				   false, probe_rsp->chan_freq, rssi, snr,
				   tsf_delta);
	if (QDF_IS_STATUS_ERROR(status))
		pe_err("failed to add assoc link probe rsp %d freq %d", status,
		       probe_rsp->chan_freq);
	if (session_entry->curr_op_freq != probe_rsp->chan_freq)
		pe_debug("probe_rsp->chan_freq %d curr_op_freq %d mismatching",
			 probe_rsp->chan_freq, session_entry->curr_op_freq);

	lim_update_mlo_mgr_info(mac_ctx, session_entry->vdev, mac_addr,
				session_entry->lim_join_req->assoc_link_id,
				session_entry->curr_op_freq);

	link_info = mlo_mgr_get_ap_link_by_link_id(
			session_entry->vdev->mlo_dev_ctx,
			session_entry->lim_join_req->assoc_link_id);
	if (!link_info) {
		pe_err("fail to get link info for link id %d",
		       session_entry->lim_join_req->assoc_link_id);
		return QDF_STATUS_E_INVAL;
	}

	if (!link_info->link_chan_info ||
	    !link_info->link_chan_info->ch_freq) {
		pe_err("fail to update ch freq for link id %d, freq %d",
		       session_entry->lim_join_req->assoc_link_id,
		       probe_rsp->chan_freq);
		return QDF_STATUS_E_INVAL;
	}

	return QDF_STATUS_SUCCESS;
}
#else
static inline QDF_STATUS
lim_update_mlo_mgr_prb_info(struct mac_context *mac_ctx,
			    struct pe_session *session_entry,
			    struct qdf_mac_addr *mac_addr,
			    tpSirProbeRespBeacon probe_rsp,
			    uint8_t *probe_rsp_frm,
			    uint32_t probe_rsp_len,
			    int8_t rssi,
			    uint8_t snr,
			    uint32_t tsf_delta)
{
	return QDF_STATUS_SUCCESS;
}
#endif

#ifdef WLAN_FEATURE_11BE_MLO
static bool
lim_validate_probe_rsp_mld_addr(struct pe_session *session,
				tpSirProbeRespBeacon probe_rsp)
{
	QDF_STATUS status;
	struct wlan_mlo_ie *mlo_ie;
	struct qdf_mac_addr curr_bss_mld;
	struct qdf_mac_addr *probe_rsp_mld;

	/* If ML-IE is not present or if the VDEV is not MLO return success */
	if (!probe_rsp->mlo_ie.mlo_ie_present ||
	    !wlan_vdev_mlme_is_mlo_vdev(session->vdev))
		return true;

	status = wlan_vdev_get_bss_peer_mld_mac(session->vdev, &curr_bss_mld);
	if (QDF_IS_STATUS_ERROR(status)) {
		pe_err("Failed to fetch MLD address for ML VDEV");
		return false;
	}

	mlo_ie = &probe_rsp->mlo_ie.mlo_ie;
	probe_rsp_mld =	(struct qdf_mac_addr *)mlo_ie->mld_mac_addr;
	if (qdf_is_macaddr_zero(probe_rsp_mld) ||
	    !qdf_is_macaddr_equal(probe_rsp_mld, &curr_bss_mld)) {
		pe_err("prb rsp MLD " QDF_MAC_ADDR_FMT ", bss peer MLD " QDF_MAC_ADDR_FMT,
		       QDF_MAC_ADDR_REF(probe_rsp_mld->bytes),
		       QDF_MAC_ADDR_REF(curr_bss_mld.bytes));
		return false;
	}

	return true;
}
#else
static inline bool
lim_validate_probe_rsp_mld_addr(struct pe_session *session,
				tpSirProbeRespBeacon probe_rsp)
{
	return true;
}
#endif

#ifdef WLAN_FEATURE_11BN
/**
 * lim_handle_uhr_tx_ap_probe_rsp() - Handle TX AP probe response during
 *   UHR MBSSID non-TX AP connection.
 *
 * @mac_ctx:       Global MAC context
 * @session_entry: PE session for the non-TX AP being joined
 * @probe_rsp:     Parsed probe response frame
 * @ie_start:      Probe response IE pointer
 * @ie_len:        Probe response len
 *
 * When joining a UHR MBSSID non-TX AP, the join probe was redirected to the
 * TX AP (trans_bssid) since the TX AP's UHR CAP IE is only present in probe
 * responses. This handler intercepts the TX AP probe response, extracts the
 * UHR IEs, stops the join timers, restores the non-TX BSSID, and posts
 * JOIN_CNF to proceed to authentication against the non-TX AP.
 *
 * Must be called before lim_update_mlo_mgr_prb_info() to prevent the TX AP
 * frame from being silently dropped in MLO sessions.
 *
 * Return: true if handled (caller must goto mem_free), false otherwise.
 */
static bool
lim_handle_uhr_tx_ap_probe_rsp(struct mac_context *mac_ctx,
			       struct pe_session *session_entry,
			       tSirProbeRespBeacon *probe_rsp,
			       uint8_t *ie_start,
			       uint32_t ie_len)
{
	struct qdf_mac_addr nontx_bssid;
	tLimMlmJoinCnf join_cnf;

	if (session_entry->limMlmState != eLIM_MLM_WT_JOIN_BEACON_STATE ||
	    !session_entry->uhr_nontx_mbssid_probe_to_tx_ap)
		return false;

	pe_debug("vdev %d: UHR MBSSID non-TX: TX AP probe rsp, extracting UHR IEs",
		 session_entry->vdev_id);

	/* UHR CAP intersection happens at assoc response time */
	if (!probe_rsp->uhr_cap_ie.present)
		pe_warn("vdev %d: TX AP probe rsp missing UHR CAP IE",
			session_entry->vdev_id);

	/* Extract full UHR OP IE from TX AP probe response */
	if (probe_rsp->uhr_op_ie.present) {
		qdf_mem_copy(&session_entry->uhr_op_ie, &probe_rsp->uhr_op_ie,
			     sizeof(session_entry->uhr_op_ie));
		pe_debug("vdev %d: UHR OP updated from TX AP: dps=%d npca=%d dbe=%d pedca=%d",
			 session_entry->vdev_id,
			 probe_rsp->uhr_op_ie.dps_enabled,
			 probe_rsp->uhr_op_ie.npca_enabled,
			 probe_rsp->uhr_op_ie.dbe_enabled,
			 probe_rsp->uhr_op_ie.p_edca_enabled);
	}

	/*
	 * Edge case: session->dot11mode was EHT because the non-TX profile
	 * excluded UHR OP via non-inheritance, but the TX AP probe rsp
	 * confirms UHR capability. Upgrade the session to UHR mode.
	 */
	if (!IS_DOT11_MODE_UHR(session_entry->dot11mode) &&
	    probe_rsp->uhr_op_ie.present) {
		pe_debug("vdev %d: UHR MBSSID: upgrading dot11mode EHT -> UHR",
			 session_entry->vdev_id);
		session_entry->dot11mode = MLME_DOT11_MODE_11BN;
		lim_update_session_uhr_capable(session_entry, true);
		lim_copy_join_req_uhr_cap(session_entry);
	}

	lim_deactivate_and_change_timer(mac_ctx, eLIM_JOIN_FAIL_TIMER);
	lim_deactivate_and_change_timer(mac_ctx,
					eLIM_PERIODIC_JOIN_PROBE_REQ_TIMER);

	/* Update non-TX scan entry with full UHR IEs from TX probe rsp */
	qdf_mem_copy(&nontx_bssid, session_entry->saved_nontx_bssid,
		     QDF_MAC_ADDR_SIZE);
	util_scan_update_nontx_entry_uhr_ies(mac_ctx->pdev, &nontx_bssid,
					     ie_start, ie_len);

	/* Restore non-TX BSSID before posting JOIN_CNF */
	qdf_mem_copy(session_entry->bssId, session_entry->saved_nontx_bssid,
		     QDF_MAC_ADDR_SIZE);
	session_entry->uhr_nontx_mbssid_probe_to_tx_ap = false;
	/* Restore filter->sta_bssid back to non-TX BSSID */
	lim_set_bcn_probe_filter(mac_ctx, session_entry, 0);

	session_entry->limMlmState    = eLIM_MLM_JOINED_STATE;
	join_cnf.sessionId      = session_entry->peSessionId;
	join_cnf.resultCode     = eSIR_SME_SUCCESS;
	join_cnf.protStatusCode = STATUS_SUCCESS;
	lim_post_sme_message(mac_ctx, LIM_MLM_JOIN_CNF, (uint32_t *)&join_cnf);
	return true;
}
#else
static inline bool
lim_handle_uhr_tx_ap_probe_rsp(struct mac_context *mac_ctx,
			       struct pe_session *session_entry,
			       tSirProbeRespBeacon *probe_rsp,
			       uint8_t *ie_start,
			       uint32_t ie_len)
{
	return false;
}
#endif /* WLAN_FEATURE_11BN */

#ifdef WLAN_FEATURE_MULTI_LINK_SAP
/**
 * lim_process_mcst_ie_in_probe_rsp_frame() - Process MCST IE in probe response
 * @mac_ctx: MAC context
 * @session: PE session
 * @probe_rsp: Probe response beacon structure
 *
 * This function processes MCST IE in probe response frame and sets
 * mlo_link_in_cac flag if the link is in CAC state.
 *
 * Return: None
 */
static void
lim_process_mcst_ie_in_probe_rsp_frame(struct mac_context *mac_ctx,
				       struct pe_session *session,
				       tpSirProbeRespBeacon probe_rsp)
{
	uint8_t link_id;
	const uint8_t *mcst_ie;

	if (!session || !probe_rsp || !mac_ctx) {
		pe_err("invalid input parameters");
		return;
	}

	/* Check if probe response contains MCST IE in per-STA profile */
	if (!probe_rsp->mlo_ie.mlo_ie_present)
		return;

	if (session->mlo_sta_cac_info.mlo_link_in_cac)
		return;
	pe_debug("num_sta_profile=%d",
		 probe_rsp->mlo_ie.mlo_ie.num_sta_profile);

	/* Parse per-STA profiles to find MCST IE */
	for (int i = 0; i < probe_rsp->mlo_ie.mlo_ie.num_sta_profile; i++) {
		uint8_t *per_sta_pro = probe_rsp->mlo_ie.mlo_ie.sta_profile[i].data;
		uint32_t per_sta_pro_len = probe_rsp->mlo_ie.mlo_ie.sta_profile[i].num_data;
		uint16_t stacontrol;
		uint8_t *sta_pro;
		uint32_t sta_pro_len;
		uint8_t sta_info_len;
		uint8_t mcst_ext_id = WLAN_EXTN_ELEMID_MAX_CHAN_SWITCH_TIME;
		uint32_t min_len = sizeof(struct subelem_header) +
				   WLAN_ML_BV_LINFO_PERSTAPROF_STACTRL_SIZE + 1;

		/*
		 * Validate the per-STA profile is long enough to hold the
		 * subelement header, STA control field and the STA info length
		 * byte before dereferencing them, to avoid an out-of-bounds
		 * read from a malformed frame.
		 */
		if (!per_sta_pro || per_sta_pro_len < min_len) {
			pe_err("vdev %d: per-STA profile too short (%u)",
			       session->vdev_id, per_sta_pro_len);
			continue;
		}

		stacontrol = *(uint16_t *)(per_sta_pro + sizeof(struct subelem_header));
		sta_info_len = *(uint8_t *)(per_sta_pro + sizeof(struct subelem_header) +
					    WLAN_ML_BV_LINFO_PERSTAPROF_STACTRL_SIZE);

		{
			uint32_t hdr_sz = sizeof(struct subelem_header) +
					  WLAN_ML_BV_LINFO_PERSTAPROF_STACTRL_SIZE +
					  sta_info_len +
					  WLAN_CAPABILITYINFO_LEN;

			if (per_sta_pro_len <= hdr_sz) {
				pe_err("vdev %d: per-STA profile too short (%u)",
				       session->vdev_id, per_sta_pro_len);
				continue;
			}
			sta_pro = per_sta_pro + hdr_sz;
			sta_pro_len = per_sta_pro_len - hdr_sz;
		}

		/* Look for MCST IE (Maximum Channel Switch Time IE).
		 * MCST IE is an Extended Element: EID=255 (WLAN_MAC_EID_EXT),
		 * ExtID=52 (WLAN_EXTN_ELEMID_MAX_CHAN_SWITCH_TIME).
		 * Must use wlan_get_ext_ie_ptr_from_ext_id() which searches
		 * for EID=255 then matches ExtID. Using wlan_get_ie_ptr_from_eid(52,...)
		 * would search for EID=52 which is WRONG - MCST IE first byte is 255.
		 */
		mcst_ie = wlan_get_ext_ie_ptr_from_ext_id(&mcst_ext_id, 1,
							  sta_pro, sta_pro_len);

		if (mcst_ie) {
			link_id = QDF_GET_BITS(stacontrol,
					       WLAN_ML_BV_LINFO_PERSTAPROF_STACTRL_LINKID_IDX,
					       WLAN_ML_BV_LINFO_PERSTAPROF_STACTRL_LINKID_BITS);
			pe_debug("vdev %d: Found MCST IE in probe rsp for link %d, set mlo_link_in_cac=true",
				 session->vdev_id, link_id);

			session->mlo_sta_cac_info.mlo_link_in_cac = true;
			session->mlo_sta_cac_info.cac_link_id = link_id;

			break;
		}
		pe_debug("mcst not found");
	}
}
#else
static void
lim_process_mcst_ie_in_probe_rsp_frame(struct mac_context *mac_ctx,
				       struct pe_session *session,
				       tpSirProbeRespBeacon probe_rsp)
{
}
#endif

/**
 * lim_process_probe_rsp_frame() - processes received Probe Response frame
 * @mac_ctx: Pointer to Global MAC structure
 * @rx_Packet_info: A pointer to Buffer descriptor + associated PDUs
 * @session_entry: Handle to the session.
 *
 * This function processes received Probe Response frame.
 * Frames with out-of-order IEs are dropped.
 * In case of IBSS, join 'success' makes MLM state machine
 * transition into 'BSS started' state. This may have to change
 * depending on supporting what kinda Authentication in IBSS.
 *
 * Return: None
 */
void
lim_process_probe_rsp_frame(struct mac_context *mac_ctx, uint8_t *rx_Packet_info,
			    struct pe_session *session_entry)
{
	uint8_t *body;
	uint32_t frame_len = 0;
	tSirMacAddr current_bssid;
	tpSirMacMgmtHdr header;
	tSirProbeRespBeacon *probe_rsp;
	uint32_t chan_freq = 0;
	uint8_t bpcc;
	bool cu_flag = true;
	QDF_STATUS status;

	if (!session_entry) {
		pe_err("session_entry is NULL");
		return;
	}

	probe_rsp = qdf_mem_malloc(sizeof(tSirProbeRespBeacon));
	if (!probe_rsp) {
		pe_err("Unable to allocate memory");
		return;
	}

	probe_rsp->ssId.length = 0;
	probe_rsp->wpa.length = 0;

	header = WMA_GET_RX_MAC_HEADER(rx_Packet_info);

	mac_ctx->lim.bss_rssi = (int8_t)
				WMA_GET_RX_RSSI_NORMALIZED(rx_Packet_info);

	/* Validate IE information before processing Probe Response Frame */
	if (lim_validate_ie_information_in_probe_rsp_frame(mac_ctx,
				rx_Packet_info) !=
		QDF_STATUS_SUCCESS) {
		pe_err("Parse error ProbeResponse, length=%d", frame_len);
		goto mem_free;
	}

	frame_len = WMA_GET_RX_PAYLOAD_LEN(rx_Packet_info);
	/* Get pointer to Probe Response frame body */
	body = WMA_GET_RX_MPDU_DATA(rx_Packet_info);
		/* Enforce Mandatory IEs */
	if ((sir_convert_probe_frame2_struct(mac_ctx,
		body, frame_len, probe_rsp) == QDF_STATUS_E_FAILURE) ||
		!probe_rsp->ssidPresent) {
		pe_err("Parse error ProbeResponse, length=%d", frame_len);
		goto mem_free;
	}
#ifdef WLAN_FEATURE_11BN
	if (IS_DOT11_MODE_UHR(session_entry->dot11mode) &&
	    probe_rsp->uhr_cap_ie.present)
		session_entry->ap_uhr_cap = probe_rsp->uhr_cap_ie;
#endif

	/* Process MCST IE for MLO STA */
	if (wlan_vdev_mlme_get_opmode(session_entry->vdev) == QDF_STA_MODE &&
	    wlan_vdev_mlme_is_mlo_vdev(session_entry->vdev)) {
		pe_debug("process mlo probe rsp");
		lim_process_mcst_ie_in_probe_rsp_frame(mac_ctx, session_entry,
						       probe_rsp);
	}

	if (!probe_rsp->chan_freq) {
		probe_rsp->chan_freq = WMA_GET_RX_FREQ(rx_Packet_info);
	} else if (probe_rsp->chan_freq != WMA_GET_RX_FREQ(rx_Packet_info)) {
		pe_debug("mismatch freq %d rx %d op %d",
			 probe_rsp->chan_freq,
			 WMA_GET_RX_FREQ(rx_Packet_info),
			 session_entry->curr_op_freq);
		if (WMA_GET_RX_FREQ(rx_Packet_info) ==
					session_entry->curr_op_freq)
			probe_rsp->chan_freq = WMA_GET_RX_FREQ(rx_Packet_info);
	}

	/*
	 * UHR MBSSID non-TX AP: if we are waiting for a TX AP probe rsp,
	 * handle it here before any MLO or session checks that may filter
	 * by BSSID. Returns true and completes the join if handled.
	 * ie_start = body + 12 skips the fixed-length probe response header
	 * (timestamp 8B + beacon interval 2B + capability 2B).
	 */
	if (lim_handle_uhr_tx_ap_probe_rsp(mac_ctx, session_entry, probe_rsp,
					   body + 12, frame_len - 12))
		goto mem_free;

	if (!lim_validate_probe_rsp_mld_addr(session_entry, probe_rsp))
		goto mem_free;

	status =
	lim_update_mlo_mgr_prb_info(mac_ctx, session_entry,
				    (struct qdf_mac_addr *)header->bssId,
				    probe_rsp,
				    (uint8_t *)header,
				    WMA_GET_RX_MPDU_LEN(rx_Packet_info),
				    mac_ctx->lim.bss_rssi,
				    WMA_GET_RX_SNR(rx_Packet_info),
				    WMA_GET_RX_TSF_DELTA(rx_Packet_info));
	if (QDF_IS_STATUS_ERROR(status)) {
		pe_err("fail to update mlo info status %d rx freq %d prb freq %d op freq %d",
		       status, WMA_GET_RX_FREQ(rx_Packet_info),
		       probe_rsp->chan_freq, session_entry->curr_op_freq);
		goto mem_free;
	}

	lim_process_bcn_prb_rsp_t2lm(mac_ctx, session_entry, probe_rsp);
	lim_gen_link_specific_probe_rsp(mac_ctx, session_entry,
					probe_rsp,
					body,
					frame_len,
					mac_ctx->lim.bss_rssi);

	if (mlo_is_mld_sta(session_entry->vdev) &&
	    wlan_cm_is_vdev_connected(session_entry->vdev)) {
		cu_flag = false;
		status = lim_get_bpcc_from_mlo_ie(probe_rsp, &bpcc);
		if (QDF_IS_STATUS_SUCCESS(status)) {
			uint8_t link_id =
				wlan_vdev_get_link_id(session_entry->vdev);

			cu_flag = lim_check_cu_happens(session_entry->vdev,
						       link_id, bpcc);
		}
		lim_process_cu_for_probe_rsp(mac_ctx, session_entry,
					     rx_Packet_info);
	}

	if (session_entry->limMlmState ==
			eLIM_MLM_WT_JOIN_BEACON_STATE) {
		/*
		 * Either Beacon/probe response is required.
		 * Hence store it in same buffer.
		 */
		if (session_entry->beacon) {
			qdf_mem_free(session_entry->beacon);
			session_entry->beacon = NULL;
			session_entry->bcnLen = 0;
		}
		session_entry->bcnLen =
			WMA_GET_RX_MPDU_LEN(rx_Packet_info);
		session_entry->beacon =
			qdf_mem_malloc(session_entry->bcnLen);
		if (!session_entry->beacon) {
			pe_err("No Memory to store beacon");
		} else {
			/*
			 * Store the whole ProbeRsp frame.
			 * This is sent to csr/hdd in join cnf response.
			 */
			qdf_mem_copy(session_entry->beacon,
				     WMA_GET_RX_MAC_HEADER
					     (rx_Packet_info),
				     session_entry->bcnLen);
		}
		/* STA in WT_JOIN_BEACON_STATE */
		mgmt_txrx_frame_hex_dump((uint8_t *)header,
					 WMA_GET_RX_MPDU_LEN(rx_Packet_info),
					 false);
		lim_check_and_announce_join_success(mac_ctx, probe_rsp,
						header,
						session_entry);

	} else if (session_entry->limMlmState ==
		   eLIM_MLM_LINK_ESTABLISHED_STATE) {
		/*
		 * Check if this Probe Response is for
		 * our Probe Request sent upon reaching
		 * heart beat threshold
		 */
		sir_copy_mac_addr(current_bssid, session_entry->bssId);
		if (qdf_mem_cmp(current_bssid, header->bssId,
				sizeof(tSirMacAddr))) {
			goto mem_free;
		}
		if (!LIM_IS_CONNECTION_ACTIVE(session_entry)) {
			pe_warn("Recved Probe Resp from AP,AP-alive");
			if (probe_rsp->HTInfo.present) {
				chan_freq =
				    wlan_reg_legacy_chan_to_freq(mac_ctx->pdev,
								 probe_rsp->HTInfo.primaryChannel);
				lim_received_hb_handler(mac_ctx, chan_freq,
							session_entry);
			} else
				lim_received_hb_handler(mac_ctx,
							probe_rsp->chan_freq,
							session_entry);
		}

		if (!cu_flag)
			goto mem_free;

		lim_process_updated_ies_in_probe_rsp(mac_ctx, session_entry,
						     probe_rsp);
	}

mem_free:
	qdf_mem_free(probe_rsp);

	/* Ignore Probe Response frame in all other states */
	return;
}
