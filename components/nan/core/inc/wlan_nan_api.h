/*
 * Copyright (c) 2017-2021 The Linux Foundation. All rights reserved.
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

/**
 * DOC: contains nan definitions exposed to other modules
 */

#ifndef _WLAN_NAN_API_H_
#define _WLAN_NAN_API_H_

#include "wlan_objmgr_peer_obj.h"
#include "wlan_policy_mgr_public_struct.h"
#include "qdf_status.h"
#include <nan_public_structs.h>
#include <wlan_cp_stats_chipset_stats.h>
#include "cfg_nan_api.h"

#ifdef WLAN_FEATURE_NAN

#include "../src/nan_main_i.h"

/* don't allow FW to send NAN event */
#define NAN_INVALID_DW_TIME 0

#if defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE) && defined(WLAN_FEATURE_NAN)
/* -----------------------------------------------------------------------
 * NAN Follow-up OAF frame parsing
 *
 * DOC: NAN Follow-up Over-the-Air Frame (OAF) parsing declarations.
 *
 * This implements in-driver parsing of received NAN public action frames
 * carrying NAN Pairing Bootstrapping (NPBA) or Shared Key Descriptor
 * attributes, mirroring the hostap logic:
 *
 *   wpa_supplicant/nan_supplicant.c  wpas_nan_de_receive()
 *   src/nan/nan.c                    nan_process_followup()
 *   src/nan/nan_util.c               nan_parse_attrs()
 *   src/nan/nan_bootstrap.c          nan_bootstrap_handle_rx()
 *   src/nan/nan_pairing.c            nan_pairing_followup_rx()
 *
 * Call chain:
 *   nan_process_followup_ind()
 *     └─ nan_followup_parse_oaf_attrs()  [OAF NAN attribute loop]
 *           ├─ has_npba  ──► nan_followup_bootstrap_handle_rx()
 *           └─ has_shared_key_desc ──► nan_followup_pairing_rx()
 *
 * OAF NAN attribute IDs used (Wi-Fi Aware spec v4.0, Table 27):
 *   NAN_OAF_ATTR_NPBA            (0x1e/30) - NAN Pairing Bootstrapping Attr
 *   NAN_OAF_ATTR_SHARED_KEY_DESC (0x22/34) - Shared Key Descriptor
 *   NAN_OAF_ATTR_EXT_SERVICE_INFO(0x1d/29) - Extended SSI
 *   NAN_OAF_ATTR_SDEA            (0x18/24) - SDEA control
 *
 * There is no standalone "Service Info" attribute ID. For a Follow-up
 * frame, the Service Specific Info (SSI) is instead an optional sub-field
 * nested inside the SDA (attr id 0x03) body.
 * -----------------------------------------------------------------------
 */

/* -----------------------------------------------------------------------
 * NPBA (NAN Pairing Bootstrapping Attribute) type values
 * Wi-Fi Aware Spec v4.0, Table 111
 * -----------------------------------------------------------------------
 */

/** NAN_PBA_TYPE_ADVERTISE - NPBA type: Advertise (ignored on RX) */
#define NAN_PBA_TYPE_ADVERTISE   0
/** NAN_PBA_TYPE_REQUEST - NPBA type: Bootstrap Request */
#define NAN_PBA_TYPE_REQUEST     1
/** NAN_PBA_TYPE_RESPONSE - NPBA type: Bootstrap Response */
#define NAN_PBA_TYPE_RESPONSE    2

/* NPBA status values */
/** NAN_PBA_STATUS_ACCEPTED - Bootstrap accepted */
#define NAN_PBA_STATUS_ACCEPTED  0
/** NAN_PBA_STATUS_REJECTED - Bootstrap rejected */
#define NAN_PBA_STATUS_REJECTED  1
/** NAN_PBA_STATUS_COMEBACK - Comeback required */
#define NAN_PBA_STATUS_COMEBACK  2

/** NAN_BOOTSTRAP_COOKIE_MAX_LEN - Maximum comeback cookie length */
#define NAN_BOOTSTRAP_COOKIE_MAX_LEN  64

/**
 * struct nan_followup_npba - Parsed NAN Pairing Bootstrapping Attribute
 *
 * @dialog_token: Dialog token from the NPBA
 * @type: NPBA type (NAN_PBA_TYPE_REQUEST / NAN_PBA_TYPE_RESPONSE)
 * @status: NPBA status (NAN_PBA_STATUS_ACCEPTED/REJECTED/COMEBACK)
 * @reason_code: Reason code (valid when status == REJECTED)
 * @pbm: Pairing Bootstrapping Method bitmap (LE16)
 * @comeback_after: Comeback-after time in TU (valid when status == COMEBACK
 *                  and type == RESPONSE)
 * @cookie: Pointer to comeback cookie data (points into original buffer,
 *          valid when status == COMEBACK)
 * @cookie_len: Length of comeback cookie in bytes
 */
struct nan_followup_npba {
	uint8_t  dialog_token;
	uint8_t  type;
	uint8_t  status;
	uint8_t  reason_code;
	uint16_t pbm;
	uint16_t comeback_after;
	const uint8_t *cookie;
	uint8_t  cookie_len;
};

/**
 * struct nan_followup_attrs - Attributes parsed from NAN_MSG_ID_FOLLOWUP_IND
 *
 * @peer_addr:          Peer NMI (NAN Management Interface) MAC address
 * @has_peer_addr:      True if NAN_TLV_TYPE_MAC_ADDRESS was found
 * @match_handle:       Match handle from tNanFollowupIndParams
 *
 * @npba:               Parsed NPBA fields (valid when has_npba is true)
 * @has_npba:           True if NAN_TLV_TYPE_BOOTSTRAPPING_PARAMS was found
 *                      and successfully parsed
 *
 * @shared_key_desc:    Pointer to Shared Key Descriptor data (points into
 *                      the original event buffer; valid when
 *                      has_shared_key_desc is true)
 * @shared_key_desc_len: Length of Shared Key Descriptor in bytes
 * @has_shared_key_desc: True if NAN_TLV_TYPE_NAN_SHARED_KEY_DESC_ATTR found
 *
 * @ssi:                Service Specific Info payload (points into event buf)
 * @ssi_len:            Length of @ssi in bytes
 * @has_ssi:            True if NAN_TLV_TYPE_SERVICE_SPECIFIC_INFO found
 *
 * @ext_ssi:            Extended SSI payload (points into event buf)
 * @ext_ssi_len:        Length of @ext_ssi in bytes
 * @has_ext_ssi:        True if NAN_TLV_TYPE_EXT_SERVICE_SPECIFIC_INFO found
 *
 * @sdea_ctrl:          SDEA control field (lower 16 OTA bits of
 *                      tNanSdeaCtrlParamsTlv); valid when has_sdea is true
 * @has_sdea:           True if NAN_TLV_TYPE_SDEA_CTRL_PARAMS found
 *
 * @pairing_setup:      True if peer's NAN pairing setup bit is set
 *                      (tNanPairingParamsMatchTlv.pairing_setup_required)
 * @pairing_cache:      True if peer's NPK/NIK caching bit is set
 *                      (tNanPairingParamsMatchTlv.npk_nik_caching_required)
 * @has_pairing_params: True if NAN_TLV_TYPE_PAIRING_MATCH_PARAMS found
 *
 * @csid:               NAN Cipher Suite ID from NAN_TLV_TYPE_NAN_CSID_EXT
 *                      (or NAN_TLV_TYPE_NAN_CSID as fallback); valid when
 *                      has_csid is true
 * @has_csid:           True if a CSID TLV was found
 *
 * @rssi:               Received signal strength in dBm (signed)
 * @has_rssi:           True if NAN_TLV_TYPE_RECEIVED_RSSI_VALUE found
 */
struct nan_followup_attrs {
	struct qdf_mac_addr peer_addr;
	bool has_peer_addr;
	uint32_t match_handle;

	struct nan_followup_npba npba;
	bool has_npba;

	const uint8_t *shared_key_desc;
	uint16_t shared_key_desc_len;
	bool has_shared_key_desc;

	const uint8_t *ssi;
	uint8_t ssi_len;
	bool has_ssi;

	const uint8_t *ext_ssi;
	uint16_t ext_ssi_len;
	bool has_ext_ssi;

	uint16_t sdea_ctrl;
	bool has_sdea;

	bool pairing_setup;
	bool pairing_cache;
	bool has_pairing_params;

	uint32_t csid;
	bool has_csid;

	int8_t rssi;
	bool has_rssi;
};

/* -----------------------------------------------------------------------
 * Firmware TLV helpers
 *
 * The NAN firmware uses a 4-byte TLV header:
 *   [2 bytes LE type][2 bytes LE length][<length> bytes data]
 * -----------------------------------------------------------------------
 */

/** NAN_FW_TLV_HDR_SIZE - Size of the firmware TLV header in bytes */
#define NAN_FW_TLV_HDR_SIZE  4

/**
 * nan_fw_tlv_type() - Extract TLV type from firmware TLV header
 * @tlv: Pointer to the start of the TLV (type field)
 *
 * Return: 16-bit TLV type (little-endian)
 */
static inline uint16_t nan_fw_tlv_type(const uint8_t *tlv)
{
	return (uint16_t)(tlv[0] | ((uint16_t)tlv[1] << 8));
}

/**
 * nan_fw_tlv_len() - Extract TLV length from firmware TLV header
 * @tlv: Pointer to the start of the TLV (type field)
 *
 * Return: 16-bit TLV length (little-endian)
 */
static inline uint16_t nan_fw_tlv_len(const uint8_t *tlv)
{
	return (uint16_t)(tlv[2] | ((uint16_t)tlv[3] << 8));
}

/* -----------------------------------------------------------------------
 * Shared Key Descriptor (SKD) constants
 *
 * Wire layout of the Shared Key Descriptor (from the attribute data):
 *
 *   struct nan_shared_key { ...header... u8 key[]; }
 *   struct wpa_eapol_key  { u8 descriptor_type;
 *                           u8 key_info[2];   <- BE16 flags
 *                           ...
 *                           u8 key_data[];    <- [2B BE len][encrypted blob] }
 * -----------------------------------------------------------------------
 */

/* Offsets within the Shared Key Descriptor attribute data */
#define NAN_SKD_KEY_INFO_OFFSET    1   /* byte offset to key_info[2] in
					* wpa_eapol_key (after descriptor_type)
					*/
#define NAN_SKD_KEY_INFO_SIZE      2   /* key_info is 2 bytes (BE16) */

/* WPA key_info flag bits (from IEEE 802.11 / WPA spec).
 * Named with EAPOL_ prefix to match the existing driver convention used in
 * qca-wifi-host-cmn/qdf/linux/src/qdf_nbuf.c (EAPOL_WPA_KEY_INFO_*).
 */
#define EAPOL_WPA_KEY_INFO_KEY_TYPE      BIT(3)   /* 1 = pairwise, 0 = group */
#define EAPOL_WPA_KEY_INFO_ENCR_KEY_DATA BIT(12)  /* encrypted key data */

/* Minimum wpa_eapol_key size before key_data_len field:
 * descriptor_type(1) + key_info(2) + key_length(2) + replay_counter(8)
 * + key_nonce(32) + key_iv(16) + key_rsc(8) + reserved(8) + key_mic(16)
 * = 93 bytes
 */
#define NAN_EAPOL_KEY_FIXED_LEN    93

/**
 * NAN_SHARED_KEY_HDR_SIZE - Size of nan_shared_key header in bytes.
 *
 * The nan_shared_key structure is defined in hostap but not in the driver.
 * This value is assumed to be 4 bytes based on the Wi-Fi Aware spec.
 * If nan_shared_key is ever defined in the driver, replace this constant
 * with sizeof(struct nan_shared_key) and add a BUILD_BUG_ON to verify.
 */
#define NAN_SHARED_KEY_HDR_SIZE    4

/* Minimum Shared Key Descriptor attribute length:
 * nan_shared_key header (NAN_SHARED_KEY_HDR_SIZE) + wpa_eapol_key fixed
 * (NAN_EAPOL_KEY_FIXED_LEN) + 2B key_data_len = 99 bytes
 */
#define NAN_SKD_MIN_ATTR_LEN       (NAN_SHARED_KEY_HDR_SIZE + \
				    NAN_EAPOL_KEY_FIXED_LEN + 2)

/* Loose sanity check for the TLV parser: at minimum a few header bytes
 * must be present before accepting the TLV. The strict structural check
 * (NAN_SKD_MIN_ATTR_LEN = 99 bytes) is applied in nan_followup_pairing_rx()
 * after the TLV has been accepted by the loop.
 */
#define NAN_SKD_SANITY_MIN_LEN     32

/* -----------------------------------------------------------------------
 * NAN Over-the-Air Follow-up (OAF) frame layout constants
 *
 * Buffer layout passed from lim_process_action_frame_no_session():
 *   buf = (uint8_t *)mac_hdr,  buf_len = frame_len + sizeof(tSirMacMgmtHdr)
 *
 * NAN SDF (Service Discovery Frame) — OUI type 0x13:
 *   Offset  Size  Field
 *   ------  ----  -----------------------------------------------
 *     0     24    tSirMacMgmtHdr  (802.11 management header)
 *    24      1    category  (0x04 = Public Action)
 *    25      1    actionID  (0x09 = Vendor Specific Public Action)
 *    26      4    OUI       (50:6f:9a:13 = WFA NAN SDF)
 *    30     var   NAN attributes: [attr_id:u8][attr_len:u16 LE][data...]
 *
 * Note: Unlike the NAN Action Frame (NAF, OUI type 0x18) which has
 * OuiSubType and dialogToken fields after the 4-byte OUI, the NAN SDF
 * carries NAN attributes immediately after the 4-byte OUI.
 * tSirMacVendorSpecificPublicActionFrameHdr includes OuiSubType and
 * dialogToken (2 extra bytes), so we use offsetof(OuiSubType) instead
 * of sizeof() to stop at the end of the 4-byte OUI.
 * -----------------------------------------------------------------------
 */

/** NAN_OAF_HDR_SIZE - Bytes to skip to reach the first NAN attribute */
#define NAN_OAF_HDR_SIZE  \
	(sizeof(tSirMacMgmtHdr) + \
	 offsetof(tSirMacVendorSpecificPublicActionFrameHdr, OuiSubType))

/* -----------------------------------------------------------------------
 * NAN OAF attribute IDs (Wi-Fi Aware spec v4.0, Table 27)
 * Wire format per attribute: [attr_id:u8][attr_len:u16 LE][attr_body...]
 * -----------------------------------------------------------------------
 */

/** NAN_OAF_ATTR_EXT_SERVICE_INFO - Extended Service Specific Info */
#define NAN_OAF_ATTR_EXT_SERVICE_INFO  0x1d
/** NAN_OAF_ATTR_SDEA - Service Descriptor Extension Attribute */
#define NAN_OAF_ATTR_SDEA              0x18
/** NAN_OAF_ATTR_NPBA - NAN Pairing Bootstrapping Attribute */
#define NAN_OAF_ATTR_NPBA              0x1e
/** NAN_OAF_ATTR_SHARED_KEY_DESC - Shared Key Descriptor */
#define NAN_OAF_ATTR_SHARED_KEY_DESC   0x22

/* -----------------------------------------------------------------------
 * NAN OAF attribute header size
 * Each attribute: [attr_id:1][attr_len:2 LE][attr_body...]
 * -----------------------------------------------------------------------
 */

/** NAN_OAF_ATTR_HDR_SIZE - Bytes occupied by attr_id + attr_len fields */
#define NAN_OAF_ATTR_HDR_SIZE  3

/* -----------------------------------------------------------------------
 * NAN NPBA OAF wire layout (Wi-Fi Aware spec v4.0, Table 111)
 * Byte layout of the NPBA attr_body (after the 3-byte attr header):
 *
 *   Offset  Size  Field
 *   ------  ----  -----------------------------------------
 *     0      1    dialog_token
 *     1      1    type_status  (bits[7:4]=type, bits[3:0]=status)
 *     2      1    reason_code  (valid when status == REJECTED)
 *     3      2    pbm          bootstrapping method bitmap (LE16)
 *     5      2    comeback_after (LE16, TU; valid when status == COMEBACK)
 *
 * Minimum length before optional comeback_after: 5 bytes.
 * -----------------------------------------------------------------------
 */

/** NAN_OAF_NPBA_MIN_LEN - Minimum NPBA body length (no comeback_after) */
#define NAN_OAF_NPBA_MIN_LEN  5

/**
 * nan_process_followup_ind() - Entry point for NAN OAF Follow-up frame
 * @psoc: PSOC object
 * @buf: Buffer starting at tSirMacMgmtHdr (mac_hdr pointer from lim)
 * @buf_len: Total length = frame_len + sizeof(tSirMacMgmtHdr)
 *
 * Parses NAN attributes from a received NAN OAF public action frame and
 * dispatches to the bootstrap or pairing handler as appropriate.
 *
 * Return: QDF_STATUS_SUCCESS if the frame was consumed, error otherwise
 */
QDF_STATUS nan_process_followup_ind(struct wlan_objmgr_psoc *psoc,
				    const uint8_t *buf, uint32_t buf_len);

#endif /* FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE && WLAN_FEATURE_NAN */

struct wlan_objmgr_psoc;

/**
 * nan_init: initializes NAN component, called by dispatcher init
 *
 * Return: status of operation
 */
QDF_STATUS nan_init(void);

/**
 * nan_deinit: de-initializes NAN component, called by dispatcher init
 *
 * Return: status of operation
 */
QDF_STATUS nan_deinit(void);

/**
 * nan_psoc_enable: psoc enable API for NANitioning component
 * @psoc: pointer to PSOC
 *
 * Return: status of operation
 */
QDF_STATUS nan_psoc_enable(struct wlan_objmgr_psoc *psoc);

/**
 * nan_psoc_disable: psoc disable API for NANitioning component
 * @psoc: pointer to PSOC
 *
 * Return: status of operation
 */
QDF_STATUS nan_psoc_disable(struct wlan_objmgr_psoc *psoc);

/**
 * nan_get_peer_priv_obj: get NAN priv object from peer object
 * @peer: pointer to peer object
 *
 * Return: pointer to NAN peer private object
 */
static inline
struct nan_peer_priv_obj *nan_get_peer_priv_obj(struct wlan_objmgr_peer *peer)
{
	struct nan_peer_priv_obj *obj;

	if (!peer) {
		nan_err("peer is null");
		return NULL;
	}
	obj = wlan_objmgr_peer_get_comp_private_obj(peer, WLAN_UMAC_COMP_NAN);

	return obj;
}

/**
 * nan_get_vdev_priv_obj: get NAN priv object from vdev object
 * @vdev: pointer to vdev object
 *
 * Return: pointer to NAN vdev private object
 */
static inline
struct nan_vdev_priv_obj *nan_get_vdev_priv_obj(struct wlan_objmgr_vdev *vdev)
{
	struct nan_vdev_priv_obj *obj;

	if (!vdev) {
		nan_err("vdev is null");
		return NULL;
	}
	obj = wlan_objmgr_vdev_get_comp_private_obj(vdev, WLAN_UMAC_COMP_NAN);

	return obj;
}

/**
 * nan_get_psoc_priv_obj: get NAN priv object from psoc object
 * @psoc: pointer to psoc object
 *
 * Return: pointer to NAN psoc private object
 */
static inline
struct nan_psoc_priv_obj *nan_get_psoc_priv_obj(struct wlan_objmgr_psoc *psoc)
{
	struct nan_psoc_priv_obj *obj;

	if (!psoc) {
		nan_err("psoc is null");
		return NULL;
	}
	obj = wlan_objmgr_psoc_get_comp_private_obj(psoc, WLAN_UMAC_COMP_NAN);

	return obj;
}

/**
 * nan_psoc_get_tx_ops: get TX ops from the NAN private object
 * @psoc: pointer to psoc object
 *
 * Return: pointer to TX op callback
 */
static inline
struct wlan_nan_tx_ops *nan_psoc_get_tx_ops(struct wlan_objmgr_psoc *psoc)
{
	struct nan_psoc_priv_obj *nan_priv;

	if (!psoc) {
		nan_err("psoc is null");
		return NULL;
	}

	nan_priv = nan_get_psoc_priv_obj(psoc);
	if (!nan_priv) {
		nan_err("psoc private object is null");
		return NULL;
	}

	return &nan_priv->tx_ops;
}

/**
 * nan_psoc_get_rx_ops: get RX ops from the NAN private object
 * @psoc: pointer to psoc object
 *
 * Return: pointer to RX op callback
 */
static inline
struct wlan_nan_rx_ops *nan_psoc_get_rx_ops(struct wlan_objmgr_psoc *psoc)
{
	struct nan_psoc_priv_obj *nan_priv;

	if (!psoc) {
		nan_err("psoc is null");
		return NULL;
	}

	nan_priv = nan_get_psoc_priv_obj(psoc);
	if (!nan_priv) {
		nan_err("psoc private object is null");
		return NULL;
	}

	return &nan_priv->rx_ops;
}

/**
 * wlan_nan_get_connection_info: Get NAN related connection info
 * @psoc: pointer to psoc object
 * @conn_info: Coonection info structure pointer
 *
 * Return: status of operation
 */
QDF_STATUS
wlan_nan_get_connection_info(struct wlan_objmgr_psoc *psoc,
			     struct policy_mgr_vdev_entry_info *conn_info);

/**
 * wlan_nan_get_disc_24g_ch_freq: Get NAN Disc 2.4GHz channel frequency
 * @psoc: pointer to psoc object
 *
 * Return: NAN Disc 2.4GHz channel frequency
 */
qdf_freq_t wlan_nan_get_disc_24g_ch_freq(struct wlan_objmgr_psoc *psoc);

/**
 * wlan_nan_get_disc_5g_ch_freq: Get NAN Disc 5G channel frequency
 * @psoc: pointer to psoc object
 *
 * Return: NAN Disc 5G channel frequency
 */
uint32_t wlan_nan_get_disc_5g_ch_freq(struct wlan_objmgr_psoc *psoc);

/**
 * wlan_nan_get_5ghz_social_ch_freq(): Get NAN 5GHz social channel
 * @pdev: PDEV object
 *
 * This API returns 5745(channel-149) if it's valid as per regulatory rules
 * and returns 5220(channel-44) otherwise.
 *
 * Return: NAN social channel frequency
 */
qdf_freq_t
wlan_nan_get_5ghz_social_ch_freq(struct wlan_objmgr_pdev *pdev);

/**
 * wlan_nan_get_sap_conc_support: Get NAN+SAP conc support
 * @psoc: pointer to psoc object
 *
 * Return: True if NAN+SAP supported else false
 */
bool wlan_nan_get_sap_conc_support(struct wlan_objmgr_psoc *psoc);

/**
 * nan_disable_cleanup: Cleanup NAN state upon NAN disable
 * @psoc: pointer to psoc object
 *
 * Return: Cleanup NAN state upon NAN disable
 */
QDF_STATUS nan_disable_cleanup(struct wlan_objmgr_psoc *psoc);

/**
 * wlan_is_nan_allowed_on_freq() - Check if NAN is allowed on given freq
 * @pdev: pdev context
 * @freq: Frequency to be checked
 *
 * Check if NAN/NDP can be enabled on given frequency.
 *
 * Return: True if NAN is allowed on the given frequency
 */
bool wlan_is_nan_allowed_on_freq(struct wlan_objmgr_pdev *pdev, uint32_t freq);

/**
 * wlan_get_disable_6g_nan() - Check if NAN is disabled on 6Ghz
 * @psoc: psoc context
 *
 * Return: True if NAN is disabled on 6Ghz, else false.
 */

bool wlan_get_disable_6g_nan(struct wlan_objmgr_psoc *psoc);

/**
 * nan_set_ndi_state() - Set NDI state
 * @vdev: vdev context
 * @state: state
 * @func: caller function address
 *
 * Return:  SUCCESS if state is set, else failure.
 */

QDF_STATUS nan_set_ndi_state(struct wlan_objmgr_vdev *vdev,
			     enum nan_datapath_state state,
			     const char *func);

/**
 * nan_set_active_peers: set active ndi peer
 * @vdev: pointer to vdev object
 * @val: value to set
 *
 * Return: status of operation
 */
QDF_STATUS nan_set_active_peers(struct wlan_objmgr_vdev *vdev,
				uint32_t val);

/**
 * nan_handle_emlsr_concurrency()- Handle NAN+eMLSR concurrency
 * @psoc: pointer to psoc object
 * @nan_enable: Carries true if NAN is getting enabled.
 *		Carries false upon NAN enable failure/NAN disabled indication
 *
 * Return: void
 */
void nan_handle_emlsr_concurrency(struct wlan_objmgr_psoc *psoc,
				  bool nan_enable);

/**
 * wlan_nan_is_sta_sap_nan_allowed() - Check if STA + SAP + NAN allowed
 * @psoc: pointer to psoc object
 *
 * Return true if STA + SAP + NAN allowed
 */
bool wlan_nan_is_sta_sap_nan_allowed(struct wlan_objmgr_psoc *psoc);

/**
 * wlan_nan_sap_override_freq() - Return frequency of NAN 2GHz channel
 * @psoc: pointer to psoc object
 * @vdev_id: Vdev Id
 * @chan_freq: current frequency
 *
 * Return: valid NAN frequency
 */
qdf_freq_t wlan_nan_sap_override_freq(struct wlan_objmgr_psoc *psoc,
				      uint32_t vdev_id,
				      qdf_freq_t chan_freq);

/**
 * wlan_nan_is_disc_active() - Check if NAN discovery is active
 * @psoc: Pointer to PSOC object
 *
 * Return: True if Discovery is active
 */
bool wlan_nan_is_disc_active(struct wlan_objmgr_psoc *psoc);

/**
 * wlan_get_nan_config: NAN capability configuration
 * @psoc: Pointer to PSOC object
 *
 * Return: NAN capability bitmap
 */
static inline uint32_t wlan_get_nan_config(struct wlan_objmgr_psoc *psoc)
{
	struct nan_psoc_priv_obj *nan_obj = nan_get_psoc_priv_obj(psoc);

	if (!nan_obj) {
		nan_err("nan psoc priv object is NULL");
		return 0;
	}

	return nan_obj->cfg_param.nan_config;
}

struct nan_add_func_params;
struct nan_del_func_params;

/**
 * nan_discovery_add_func_req() - Process NAN discovery add function request
 * @psoc: psoc object
 * @params: NAN add function parameters with cookie
 *
 * This function:
 * 1. Validates parameters
 * 2. Creates and stores function entry with cookie
 * 3. Calls tx_ops to send request to firmware
 *
 * Return: QDF_STATUS
 */
#if defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE)
QDF_STATUS nan_discovery_add_func_req(struct wlan_objmgr_psoc *psoc,
				      struct nan_add_func_params *params);

/**
 * nan_free_func_params() - Free heap-allocated fields in nan_add_func_params
 * @params: pointer to nan_add_func_params whose buffers should be freed
 *
 * Frees all heap-allocated variable-length fields and nulls the pointers,
 * making it safe to call more than once.
 */
void nan_free_func_params(struct nan_add_func_params *params);

/**
 * nan_discovery_del_func_req() - Post NAN del function request to scheduler
 * @psoc: psoc object
 * @params: del function parameters
 *
 * Return: QDF_STATUS
 */
QDF_STATUS nan_discovery_del_func_req(struct wlan_objmgr_psoc *psoc,
				      struct nan_del_func_params *params);
#else
static inline
QDF_STATUS nan_discovery_add_func_req(struct wlan_objmgr_psoc *psoc,
				      struct nan_add_func_params *params)
{
	return QDF_STATUS_E_FAILURE;
}

static inline
void nan_free_func_params(struct nan_add_func_params *params)
{
}

static inline
QDF_STATUS nan_discovery_del_func_req(struct wlan_objmgr_psoc *psoc,
				      struct nan_del_func_params *params)
{
	return QDF_STATUS_E_NOSUPPORT;
}
#endif /* FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE */

#else /* WLAN_FEATURE_NAN */
static inline QDF_STATUS nan_init(void)
{
	return QDF_STATUS_SUCCESS;
}

static inline QDF_STATUS nan_deinit(void)
{
	return QDF_STATUS_SUCCESS;
}

static inline QDF_STATUS nan_psoc_enable(struct wlan_objmgr_psoc *psoc)
{
	return QDF_STATUS_SUCCESS;
}

static inline QDF_STATUS nan_psoc_disable(struct wlan_objmgr_psoc *psoc)
{
	return QDF_STATUS_SUCCESS;
}

static inline QDF_STATUS
wlan_nan_get_connection_info(struct wlan_objmgr_psoc *psoc,
			     struct policy_mgr_vdev_entry_info *conn_info)
{
	return QDF_STATUS_E_FAILURE;
}

static inline qdf_freq_t
wlan_nan_get_disc_24g_ch_freq(struct wlan_objmgr_psoc *psoc)
{
	return 0;
}

static inline uint32_t
wlan_nan_get_disc_5g_ch_freq(struct wlan_objmgr_psoc *psoc)
{
	return 0;
}

static inline
qdf_freq_t wlan_nan_get_5ghz_social_ch_freq(struct wlan_objmgr_pdev *pdev)
{
	return 0;
}

static inline
bool wlan_nan_get_sap_conc_support(struct wlan_objmgr_psoc *psoc)
{
	return false;
}

static inline
QDF_STATUS nan_disable_cleanup(struct wlan_objmgr_psoc *psoc)
{
	return QDF_STATUS_E_FAILURE;
}

static inline
bool wlan_is_nan_allowed_on_freq(struct wlan_objmgr_pdev *pdev, uint32_t freq)
{
	return false;
}

static inline
bool wlan_get_disable_6g_nan(struct wlan_objmgr_psoc *psoc)
{
	return false;
}

static inline QDF_STATUS nan_set_ndi_state(struct wlan_objmgr_vdev *vdev,
					   enum nan_datapath_state state,
					   const char *func)
{
	return QDF_STATUS_SUCCESS;
}

static inline QDF_STATUS nan_set_active_peers(struct wlan_objmgr_vdev *vdev,
					      uint32_t val)
{
	return QDF_STATUS_SUCCESS;
}

static inline void
nan_handle_emlsr_concurrency(struct wlan_objmgr_psoc *psoc, bool nan_enable)
{}

static inline
bool wlan_nan_is_sta_sap_nan_allowed(struct wlan_objmgr_psoc *psoc)
{
	return false;
}

static inline
qdf_freq_t wlan_nan_sap_override_freq(struct wlan_objmgr_psoc *psoc,
				      uint32_t vdev_id,
				      qdf_freq_t chan_freq)
{
	return chan_freq;
}

static inline
bool wlan_nan_is_disc_active(struct wlan_objmgr_psoc *psoc)
{
	return false;
}

static inline uint32_t wlan_get_nan_config(struct wlan_objmgr_psoc *psoc)
{
	return 0;
}
#endif /* WLAN_FEATURE_NAN */

#if defined(WLAN_FEATURE_NAN) && defined(WLAN_FEATURE_11BE_MLO)
/**
 * wlan_is_mlo_sta_nan_ndi_allowed()- Get support for MLO STA +
 * NAN Disc + NDI concurrency
 * @psoc: pointer to psoc object
 *
 * Return: True if mlo sta + nan + ndi concurrency allowed or not.
 */
bool wlan_is_mlo_sta_nan_ndi_allowed(struct wlan_objmgr_psoc *psoc);
#else
static inline bool
wlan_is_mlo_sta_nan_ndi_allowed(struct wlan_objmgr_psoc *psoc)
{
	return false;
}
#endif

#if defined(WLAN_FEATURE_NAN) && defined(WLAN_CHIPSET_STATS)
/**
 * nan_cstats_log_nan_enable_resp_evt() - Chipset stats NAN enable
 * response event
 *
 * @nan_event: pointer to nan_event_params object
 *
 * Return: void
 */
void nan_cstats_log_nan_enable_resp_evt(struct nan_event_params *nan_event);

/**
 * nan_cstats_log_nan_disable_resp_evt() - Chipset stats NAN disable
 * response event
 *
 * @vdev_id: vdev ID
 * @psoc: pointer to psoc object
 *
 * Return: void
 */
void
nan_cstats_log_nan_disable_resp_evt(uint8_t vdev_id,
				    struct wlan_objmgr_psoc *psoc);
#else
static inline void
nan_cstats_log_nan_enable_resp_evt(struct nan_event_params *nan_event)
{
}

static inline void
nan_cstats_log_nan_disable_resp_evt(uint8_t vdev_id,
				    struct wlan_objmgr_psoc *psoc)
{
}
#endif /* WLAN_FEATURE_NAN && WLAN_CHIPSET_STATS */

#if defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE) && defined(WLAN_FEATURE_NAN)
struct wma_tgt_cfg;

/**
 * nan_get_device_caps() - This API get NAN capabilities from firmware
 * @psoc: pointer to PSOC object
 * @caps: NAN capabilities
 *
 * Return: QDF STATUS
 */
QDF_STATUS nan_get_device_caps(struct wlan_objmgr_psoc *psoc,
			       struct nan_capabilities *caps);

/**
 * nan_populate_phy_caps() - Compute and cache NAN HT/VHT/HE PHY capability
 * intersection
 * @psoc: pointer to PSOC object
 * @cfg: effective target config (FW intersected with host)
 * @num_rf_chains: number of RF chains supported by the host
 * @enable_2g: whether NAN is enabled on 2.4 GHz band
 * @enable_5g: whether NAN is enabled on 5 GHz band
 * @enable_6g: whether NAN is enabled on 6 GHz band
 *
 * Intersects @cfg with NAN band enablement policy and caches the OS-agnostic
 * result for retrieval via nan_get_phy_caps().
 *
 * Return: None
 */
void nan_populate_phy_caps(struct wlan_objmgr_psoc *psoc,
			   struct wma_tgt_cfg *cfg, uint8_t num_rf_chains,
			   bool enable_2g, bool enable_5g, bool enable_6g);

/**
 * nan_get_phy_caps() - Retrieve cached NAN HT/VHT/HE PHY capability
 * intersection result
 * @psoc: pointer to PSOC object
 * @caps: output NAN PHY capability struct
 *
 * Return: None
 */
void nan_get_phy_caps(struct wlan_objmgr_psoc *psoc,
		      struct nan_phy_caps *caps);
/**
 * wlan_get_nan_init_dw_time() - get nan init dw time
 *
 * @psoc: PSOC object
 *
 * Return: NAN DW time
 */
static inline uint8_t
wlan_get_nan_init_dw_time(struct wlan_objmgr_psoc *psoc)
{
	struct nan_psoc_priv_obj *nan_obj = nan_get_psoc_priv_obj(psoc);

	if (!nan_obj) {
		return NAN_INVALID_DW_TIME;
	}

	return nan_obj->cfg_param.nan_dw_time;
}

/**
 * nan_set_local_schedule() - Set NAN local schedule
 * @params: Pointer to NAN local schedule parameters
 *
 * This function is the core implementation for setting NAN local schedule.
 * It posts a message to the scheduler which will be processed by the NAN
 * component.
 *
 * Return: QDF_STATUS - Success or appropriate error code
 */
QDF_STATUS nan_set_local_schedule(struct nan_local_sched_params *params);

/**
 * nan_set_ndp_peer_create_ctx() - cache the NDI peer create request cookie
 * @psoc: pointer to PSOC object
 * @ctx: osif_request cookie to cache, or NULL to clear it
 *
 * Return: None
 */
static inline void
nan_set_ndp_peer_create_ctx(struct wlan_objmgr_psoc *psoc, void *ctx)
{
	struct nan_psoc_priv_obj *nan_obj = nan_get_psoc_priv_obj(psoc);

	if (!nan_obj)
		return;

	nan_obj->ndp_peer_create_ctx = ctx;
}

/**
 * nan_get_ndp_peer_create_ctx() - retrieve the cached NDI peer create
 * request cookie
 * @psoc: pointer to PSOC object
 *
 * Return: cached osif_request cookie, or NULL
 */
static inline void *
nan_get_ndp_peer_create_ctx(struct wlan_objmgr_psoc *psoc)
{
	struct nan_psoc_priv_obj *nan_obj = nan_get_psoc_priv_obj(psoc);

	if (!nan_obj)
		return NULL;

	return nan_obj->ndp_peer_create_ctx;
}

/**
 * nan_set_ndp_peer_delete_ctx() - cache the NDI peer delete request cookie
 * @psoc: pointer to PSOC object
 * @ctx: osif_request cookie to cache, or NULL to clear it
 *
 * Return: None
 */
static inline void
nan_set_ndp_peer_delete_ctx(struct wlan_objmgr_psoc *psoc, void *ctx)
{
	struct nan_psoc_priv_obj *nan_obj = nan_get_psoc_priv_obj(psoc);

	if (!nan_obj)
		return;

	nan_obj->ndp_peer_delete_ctx = ctx;
}

/**
 * nan_get_ndp_peer_delete_ctx() - retrieve the cached NDI peer delete
 * request cookie
 * @psoc: pointer to PSOC object
 *
 * Return: cached osif_request cookie, or NULL
 */
static inline void *
nan_get_ndp_peer_delete_ctx(struct wlan_objmgr_psoc *psoc)
{
	struct nan_psoc_priv_obj *nan_obj = nan_get_psoc_priv_obj(psoc);

	if (!nan_obj)
		return NULL;

	return nan_obj->ndp_peer_delete_ctx;
}
#endif /* FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE && WLAN_FEATURE_NAN */

#if defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE) && defined(WLAN_FEATURE_NAN)
/**
 * wlan_nan_is_offload_enabled() - get NAN offload enable status
 *
 * @psoc: PSOC object
 *
 * Return: true if NAN offload is enabled, false otherwise
 */
static inline bool
wlan_nan_is_offload_enabled(struct wlan_objmgr_psoc *psoc)
{
	return cfg_nan_is_offload_enabled(psoc);
}
#endif /* FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE && WLAN_FEATURE_NAN */
#endif /* _WLAN_NAN_API_H_ */
