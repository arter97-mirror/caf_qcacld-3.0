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

#ifndef _NAN_PUBLIC_STRUCTS_H_
#define _NAN_PUBLIC_STRUCTS_H_

#include "qdf_types.h"
#include "qdf_status.h"
#include "scheduler_api.h"
#if defined(CONFIG_HL_SUPPORT)
#include "wlan_tgt_def_config_hl.h"
#else
#include "wlan_tgt_def_config.h"
#endif
struct wlan_objmgr_psoc;
struct wlan_objmgr_vdev;
struct nan_local_sched_rsp;
struct nan_peer_sched_params;
struct nan_peer_sched_rsp;
struct nan_peer_params_req;
struct nan_peer_params_rsp;

#ifdef NDP_TX_BW_FLOW_CTRL
enum phy_ch_width;
#endif

#define IFACE_NAME_SIZE 64
#define NDP_QOS_INFO_LEN 255
#define NDP_APP_INFO_LEN 255
#define NDP_PMK_LEN 32
#define NDP_SCID_BUF_LEN 256
#define NDP_NUM_INSTANCE_ID 255
#define NAN_MAX_SERVICE_NAME_LEN 255
#define NAN_PASSPHRASE_MIN_LEN 8
#define NAN_PASSPHRASE_MAX_LEN 63
#define NAN_CH_INFO_MAX_CHANNELS 4
#define WLAN_WAIT_TIME_NDP_END 4000

#define NAN_PSEUDO_VDEV_ID CFG_TGT_NUM_VDEV

#define NAN_SER_CMD_TIMEOUT 4000
#define NDP_SERVICE_ID_LEN 6

#define NAN_PASN_PEER_CREATE 0x0c
#define NAN_PASN_PEER_DELETE 0x0d

#define NAN_5GHZ_SOCIAL_CH_149_FREQ 5745
#define NAN_5GHZ_SOCIAL_CH_44_FREQ 5220
#define NAN_2GHZ_SOCIAL_CH_FREQ 2437

#define NAN_PARING_BIT 1

#if defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE) && defined(WLAN_FEATURE_NAN)
#define NAN_SET_CONFIGURATION_FLAG 1
#define NAN_CONFIGURATION_BIT_NUM  1
#define NAN_CONFIGURATION_BIT_ANTENNA_NUM 4

/**
 * enum nan_flag_bit - NAN flag bit enumeration
 * @NAN_FLAGS_CONFIGURABLE_SYNC_BIT: Configurable SYNC bit
 * @NAN_FLAGS_USERSPACE_DE_BIT: USERSPACE DE bit
 * @NAN_FLAGS_OFFLOAD_NDP_BIT: NDP offload bit - driver handles NAN Data Path
 *     handshake frames and data path key installation autonomously
 */
enum nan_flag_bit {
	NAN_FLAGS_CONFIGURABLE_SYNC_BIT = 0,
	NAN_FLAGS_USERSPACE_DE_BIT = 1,
	NAN_FLAGS_OFFLOAD_NDP_BIT = 2,
};

/**
 * enum nan_opmode_bit NAN OPMODE bit enumeration
 * @NAN_VHT_OPMODE_BIT: VHT OPMODE bit
 * @NAN_HE_VHT_80_80_OPMODE_BIT: HE/VHT 80-80 OPMODE bit
 * @NAN_HE_VHT_160_OPMODE_BIT: HE/VHT 160 OPMODE bit
 * @NAN_HE_OPMODE_BIT: HE OPMODE bit
 */
enum nan_opmode_bit {
	NAN_VHT_OPMODE_BIT = 0,
	NAN_HE_VHT_80_80_OPMODE_BIT = 1,
	NAN_HE_VHT_160_OPMODE_BIT = 2,
	NAN_HE_OPMODE_BIT = 3,
};

#define NAN_TX_ANT_BIT 0
#define NAN_RX_ANT_BIT 4

#define NAN_S3_SUPPORT_BIT 4

#endif /* FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE && WLAN_FEATURE_NAN */

#define NAN_MAX_BANDS 6  /* Matches NUM_NL80211_BANDS */
#define NAN_CLUSTER_ID_LEN 6
#define NAN_MAX_EXTRA_ATTRS_LEN 512
#define NAN_MAX_VENDOR_ELEMS_LEN 512

/**
 * struct nan_band_config - NAN band configuration
 * @freq: Channel frequency in MHz
 * @rssi_close: RSSI threshold for close range
 * @rssi_middle: RSSI threshold for middle range
 * @awake_dw_interval: Awake discovery window interval
 * @disable_scan: Flag to disable scan on this band
 */
struct nan_band_config {
	uint32_t freq;
	int8_t rssi_close;
	int8_t rssi_middle;
	uint8_t awake_dw_interval;
	bool disable_scan;
};

/**
 * struct nan_conf - Internal NAN configuration structure
 * @master_pref: Master preference value
 * @bands: Bitmask of bands to enable
 * @cluster_id: Cluster ID (6 bytes)
 * @cluster_id_len: Length of cluster ID
 * @scan_period: Scan period in milliseconds
 * @scan_dwell_time: Scan dwell time in milliseconds
 * @discovery_beacon_interval: Discovery beacon interval
 * @band_cfgs: Per-band configuration
 * @extra_nan_attrs: Extra NAN attributes
 * @extra_nan_attrs_len: Length of extra NAN attributes
 * @vendor_elems: Vendor specific elements
 * @vendor_elems_len: Length of vendor elements
 */
struct nan_conf {
	uint8_t master_pref;
	uint8_t bands;
	uint8_t cluster_id[NAN_CLUSTER_ID_LEN];
	uint8_t cluster_id_len;
	uint16_t scan_period;
	uint16_t scan_dwell_time;
	uint8_t discovery_beacon_interval;
	struct nan_band_config band_cfgs[NAN_MAX_BANDS];
	uint8_t extra_nan_attrs[NAN_MAX_EXTRA_ATTRS_LEN];
	uint16_t extra_nan_attrs_len;
	uint8_t vendor_elems[NAN_MAX_VENDOR_ELEMS_LEN];
	uint16_t vendor_elems_len;
};

/**
 * struct nan_change_conf_req - NAN configuration change request
 * @psoc: Pointer to the psoc object
 * @pdev: Pointer to the pdev object
 * @vdev_id: vdev id
 * @nan_conf: NAN configuration to be changed (internal struct, not kernel)
 * @param_bit_map: bitmap identifying which params changed
 */
struct nan_change_conf_req {
	struct wlan_objmgr_psoc *psoc;
	struct wlan_objmgr_pdev *pdev;
	uint8_t vdev_id;
	struct nan_conf nan_conf;
	uint32_t param_bit_map;
};

/*
 * The NAN Cluster ID is a MAC address that takes a value from
 * 50-6F-9A-01-00-00 to 50-6F-9A-01-FF-FF and is carried in the A3 field of
 * some of the NAN frames. The NAN Cluster ID is randomly chosen by the device
 * that initiates the NAN Cluster.
 */
#define NAN_CLUSTER_MATCH      "\x50\x6F\x9A\x01"
#define NAN_CLUSTER_MATCH_SIZE 4
#define NAN_CLUSTER_ID_SIZE 6

/**
 * enum nan_disable_req_type - NAN disable request type
 * @NAN_DISABLE_REQ_DEFAULT: Default NAN disable request
 * @NAN_DISABLE_REQ_NB: NB NAN disable request
 * @NAN_DISABLE_REQ_INTERNAL: Internal NAN disable request
 */
enum nan_disable_req_type {
	NAN_DISABLE_REQ_DEFAULT,
	NAN_DISABLE_REQ_NB,
	NAN_DISABLE_REQ_INTERNAL,
};

/**
 * enum nan_discovery_msg_type - NAN msg type
 * @NAN_GENERIC_REQ: Type for all the NAN requests other than enable/disable
 * @NAN_ENABLE_REQ: Request type for enabling the NAN Discovery
 * @NAN_DISABLE_REQ: Request type for disabling the NAN Discovery
 * @NAN_CHANGE_CONF_REQ: Request type for changing NAN configuration
 * @NAN_ADD_FUNC_REQ: NAN add function request
 * @NAN_DEL_FUNC_REQ: NAN delete function request (OFFLOAD_MODE only)
 */
enum nan_discovery_msg_type {
	NAN_GENERIC_REQ = 0,
	NAN_ENABLE_REQ  = 1,
	NAN_DISABLE_REQ = 2,
	NAN_CHANGE_CONF_REQ = 3,
	NAN_ADD_FUNC_REQ = 4,
	NAN_DEL_FUNC_REQ = 5,
};

/**
 * enum nan_pasn_msg_type - NAN PASN msg type
 * @NAN_PASN_PEER_CREATE_REQ: Request type for creating PASN peer
 * @NAN_PASN_PEER_DELETE_REQ: Request type for deleting PASN peer
 * @NAN_PASN_PEER_DELETE_ALL_REQ: Request type for deleting all PASN peer
 */
enum nan_pasn_msg_type {
	NAN_PASN_PEER_CREATE_REQ     = 0,
	NAN_PASN_PEER_DELETE_REQ     = 1,
	NAN_PASN_PEER_DELETE_ALL_REQ = 2,
};

/**
 * enum nan_datapath_msg_type - NDP msg type
 * @NAN_DATAPATH_INF_CREATE_REQ: ndi create request
 * @NAN_DATAPATH_INF_CREATE_RSP: ndi create response
 * @NAN_DATAPATH_INF_DELETE_REQ: ndi delete request
 * @NAN_DATAPATH_INF_DELETE_RSP: ndi delete response
 * @NDP_INITIATOR_REQ: ndp initiator request
 * @NDP_INITIATOR_RSP: ndp initiator response
 * @NDP_RESPONDER_REQ: ndp responder request
 * @NDP_RESPONDER_RSP: ndp responder response
 * @NDP_END_REQ: ndp end request
 * @NDP_END_RSP: ndp end response
 * @NDP_INDICATION: ndp indication
 * @NDP_CONFIRM: ndp confirm
 * @NDP_END_IND: ndp end indication
 * @NDP_NEW_PEER: ndp new peer created
 * @NDP_PEER_DEPARTED: ndp peer departed/deleted
 * @NDP_SCHEDULE_UPDATE: ndp schedule update
 * @NDP_END_ALL: end all NDPs request
 * @NDP_HOST_UPDATE: update host about ndp status
 * @NDP_UPDATE_CONFIG: ndp update config
 * @NAN_LOCAL_SCHEDULE_REQ: NAN local schedule request to configure time slots
 *                          and channels for NAN data path
 * @NAN_LOCAL_SCHEDULE_RSP: NAN local schedule response from firmware with
 *                          status of the schedule configuration
 * @NAN_PEER_SCHEDULE_REQ: NAN peer schedule request to configure time slots
 *                         and channels for NAN data path
 * @NAN_PEER_SCHEDULE_RSP: NAN peer schedule response from firmware with
 *                         status of the schedule configuration
 * @NAN_PEER_PARAMS_REQ: NAN peer params request to configure per-peer
 *                        capabilities and attributes for NAN data path
 * @NAN_PEER_PARAMS_RSP: NAN peer params response from firmware with
 *                        status of the peer params configuration
 * @NDP_CHANNEL_INFO: ndp channel info event
 */
enum nan_datapath_msg_type {
	NAN_DATAPATH_INF_CREATE_REQ  = 0,
	NAN_DATAPATH_INF_CREATE_RSP  = 1,
	NAN_DATAPATH_INF_DELETE_REQ  = 2,
	NAN_DATAPATH_INF_DELETE_RSP  = 3,
	NDP_INITIATOR_REQ            = 4,
	NDP_INITIATOR_RSP            = 5,
	NDP_RESPONDER_REQ            = 6,
	NDP_RESPONDER_RSP            = 7,
	NDP_END_REQ                  = 8,
	NDP_END_RSP                  = 9,
	NDP_INDICATION               = 10,
	NDP_CONFIRM                  = 11,
	NDP_END_IND                  = 12,
	NDP_NEW_PEER                 = 13,
	NDP_PEER_DEPARTED            = 14,
	NDP_SCHEDULE_UPDATE          = 15,
	NDP_END_ALL                  = 16,
	NDP_HOST_UPDATE              = 17,
	NDP_UPDATE_CONFIG            = 18,
	NAN_LOCAL_SCHEDULE_REQ       = 19,
	NAN_LOCAL_SCHEDULE_RSP       = 20,
	NAN_PEER_SCHEDULE_REQ        = 21,
	NAN_PEER_SCHEDULE_RSP        = 22,
	NAN_PEER_PARAMS_REQ          = 23,
	NAN_PEER_PARAMS_RSP          = 24,
	NDP_CHANNEL_INFO             = 25,
};

/**
 * enum nan_datapath_status_type - NDP status type
 * @NAN_DATAPATH_RSP_STATUS_SUCCESS: request was successful
 * @NAN_DATAPATH_RSP_STATUS_ERROR: request failed
 */
enum nan_datapath_status_type {
	NAN_DATAPATH_RSP_STATUS_SUCCESS = 0x00,
	NAN_DATAPATH_RSP_STATUS_ERROR = 0x01,
};

/**
 * enum nan_datapath_reason_code - NDP command rsp reason code value
 * @NAN_DATAPATH_UNSUPPORTED_CONCURRENCY: Will be used in unsupported
 *                                        concurrency cases
 * @NAN_DATAPATH_NAN_DATA_IFACE_CREATE_FAILED: ndi create failed
 * @NAN_DATAPATH_NAN_DATA_IFACE_DELETE_FAILED: ndi delete failed
 * @NAN_DATAPATH_DATA_INITIATOR_REQ_FAILED: data initiator request failed
 * @NAN_DATAPATH_DATA_RESPONDER_REQ_FAILED: data responder request failed
 * @NAN_DATAPATH_INVALID_SERVICE_INSTANCE_ID: invalid service instance id
 * @NAN_DATAPATH_INVALID_NDP_INSTANCE_ID: invalid ndp instance id
 * @NAN_DATAPATH_INVALID_RSP_CODE: invalid response code in ndp responder
 *                                 request
 * @NAN_DATAPATH_INVALID_APP_INFO_LEN: invalid app info length
 * @NAN_DATAPATH_NMF_REQ_FAIL: OTA nan mgmt frame failure for data request
 * @NAN_DATAPATH_NMF_RSP_FAIL: OTA nan mgmt frame failure for data response
 * @NAN_DATAPATH_NMF_CNF_FAIL: OTA nan mgmt frame failure for confirm
 * @NAN_DATAPATH_END_FAILED: ndp end failed
 * @NAN_DATAPATH_NMF_END_REQ_FAIL: OTA nan mgmt frame failure for data end
 * @NAN_DATAPATH_VENDOR_SPECIFIC_ERROR: other vendor specific failures
 */
enum nan_datapath_reason_code {
	NAN_DATAPATH_UNSUPPORTED_CONCURRENCY = 9000,
	NAN_DATAPATH_NAN_DATA_IFACE_CREATE_FAILED = 9001,
	NAN_DATAPATH_NAN_DATA_IFACE_DELETE_FAILED = 9002,
	NAN_DATAPATH_DATA_INITIATOR_REQ_FAILED = 9003,
	NAN_DATAPATH_DATA_RESPONDER_REQ_FAILED = 9004,
	NAN_DATAPATH_INVALID_SERVICE_INSTANCE_ID = 9005,
	NAN_DATAPATH_INVALID_NDP_INSTANCE_ID = 9006,
	NAN_DATAPATH_INVALID_RSP_CODE = 9007,
	NAN_DATAPATH_INVALID_APP_INFO_LEN = 9008,
	NAN_DATAPATH_NMF_REQ_FAIL = 9009,
	NAN_DATAPATH_NMF_RSP_FAIL = 9010,
	NAN_DATAPATH_NMF_CNF_FAIL = 9011,
	NAN_DATAPATH_END_FAILED = 9012,
	NAN_DATAPATH_NMF_END_REQ_FAIL = 9013,
	/* 9500 onwards vendor specific error codes */
	NAN_DATAPATH_VENDOR_SPECIFIC_ERROR = 9500,
};

/**
 * enum nan_datapath_response_code - responder's response code to nan data path
 * request
 * @NAN_DATAPATH_RESPONSE_ACCEPT: ndp request accepted
 * @NAN_DATAPATH_RESPONSE_REJECT: ndp request rejected
 * @NAN_DATAPATH_RESPONSE_DEFER: ndp request deferred until later (response to
 * follow any time later)
 */
enum nan_datapath_response_code {
	NAN_DATAPATH_RESPONSE_ACCEPT = 0,
	NAN_DATAPATH_RESPONSE_REJECT = 1,
	NAN_DATAPATH_RESPONSE_DEFER = 2,
};

/**
 * enum nan_datapath_accept_policy - nan data path accept policy
 * @NAN_DATAPATH_ACCEPT_POLICY_NONE: the framework will decide the policy
 * @NAN_DATAPATH_ACCEPT_POLICY_ALL: accept policy offloaded to fw
 */
enum nan_datapath_accept_policy {
	NAN_DATAPATH_ACCEPT_POLICY_NONE = 0,
	NAN_DATAPATH_ACCEPT_POLICY_ALL = 1,
};

/**
 * enum nan_datapath_self_role - nan data path role
 * @NAN_DATAPATH_ROLE_INITIATOR: initiator of nan data path request
 * @NAN_DATAPATH_ROLE_RESPONDER: responder to nan data path request
 */
enum nan_datapath_self_role {
	NAN_DATAPATH_ROLE_INITIATOR = 0,
	NAN_DATAPATH_ROLE_RESPONDER = 1,
};

/**
 * enum nan_datapath_end_type - NDP end type
 * @NAN_DATAPATH_END_TYPE_UNSPECIFIED: type is unspecified
 * @NAN_DATAPATH_END_TYPE_PEER_UNAVAILABLE: type is peer unavailable
 * @NAN_DATAPATH_END_TYPE_OTA_FRAME: NDP end frame received from peer
 */
enum nan_datapath_end_type {
	NAN_DATAPATH_END_TYPE_UNSPECIFIED = 0x00,
	NAN_DATAPATH_END_TYPE_PEER_UNAVAILABLE = 0x01,
	NAN_DATAPATH_END_TYPE_OTA_FRAME = 0x02,
};

/**
 * enum nan_datapath_end_reason_code - NDP end reason code
 * @NAN_DATAPATH_END_REASON_UNSPECIFIED: reason is unspecified
 * @NAN_DATAPATH_END_REASON_INACTIVITY: reason is peer inactivity
 * @NAN_DATAPATH_END_REASON_PEER_DATA_END: data end indication received from
 * peer
 */
enum nan_datapath_end_reason_code {
	NAN_DATAPATH_END_REASON_UNSPECIFIED = 0x00,
	NAN_DATAPATH_END_REASON_INACTIVITY = 0x01,
	NAN_DATAPATH_END_REASON_PEER_DATA_END = 0x02,
};

/**
 * enum nan_datapath_state - NAN datapath states
 * @NAN_DATA_INVALID_STATE: Invalid state
 * @NAN_DATA_NDI_CREATING_STATE: NDI create is in progress
 * @NAN_DATA_NDI_CREATED_STATE: NDI successfully created
 * @NAN_DATA_NDI_DELETING_STATE: NDI delete is in progress
 * @NAN_DATA_NDI_DELETED_STATE: NDI delete is in progress
 * @NAN_DATA_PEER_CREATE_STATE: Peer create is in progress
 * @NAN_DATA_PEER_DELETE_STATE: Peer delete is in progress
 * @NAN_DATA_CONNECTING_STATE: Data connection in progress
 * @NAN_DATA_CONNECTED_STATE: Data connection successful
 * @NAN_DATA_END_STATE: NDP end is in progress
 * @NAN_DATA_DISCONNECTED_STATE: NDP is in disconnected state
 */
enum nan_datapath_state {
	NAN_DATA_INVALID_STATE = -1,
	NAN_DATA_NDI_CREATING_STATE = 0,
	NAN_DATA_NDI_CREATED_STATE = 1,
	NAN_DATA_NDI_DELETING_STATE = 2,
	NAN_DATA_NDI_DELETED_STATE = 3,
	NAN_DATA_PEER_CREATE_STATE = 4,
	NAN_DATA_PEER_DELETE_STATE = 5,
	NAN_DATA_CONNECTING_STATE = 6,
	NAN_DATA_CONNECTED_STATE = 7,
	NAN_DATA_END_STATE = 8,
	NAN_DATA_DISCONNECTED_STATE = 9,
};

/**
 * struct nan_datapath_app_info - application info shared during ndp setup
 * @ndp_app_info_len: ndp app info length
 * @ndp_app_info: variable length application information
 */
struct nan_datapath_app_info {
	uint32_t ndp_app_info_len;
	uint8_t ndp_app_info[NDP_APP_INFO_LEN];
};

/**
 * struct nan_datapath_cfg - ndp configuration
 * @ndp_cfg_len: ndp configuration length
 * @ndp_cfg: variable length ndp configuration
 */
struct nan_datapath_cfg {
	uint32_t ndp_cfg_len;
	uint8_t ndp_cfg[NDP_QOS_INFO_LEN];
};

/**
 * struct nan_datapath_pmk - structure to hold pairwise master key
 * @pmk_len: length of pairwise master key
 * @pmk: buffer containing pairwise master key
 */
struct nan_datapath_pmk {
	uint32_t pmk_len;
	uint8_t pmk[NDP_PMK_LEN];
};

/**
 * struct nan_datapath_scid - structure to hold security context identifier
 * @scid_len: length of scid
 * @scid: scid
 */
struct nan_datapath_scid {
	uint32_t scid_len;
	uint8_t scid[NDP_SCID_BUF_LEN];
};

/**
 * struct ndp_passphrase - structure to hold passphrase
 * @passphrase_len: length of passphrase
 * @passphrase: buffer containing passphrase
 */
struct ndp_passphrase {
	uint32_t passphrase_len;
	uint8_t passphrase[NAN_PASSPHRASE_MAX_LEN];
};

/**
 * struct ndp_service_name - structure to hold service_name
 * @service_name_len: length of service_name
 * @service_name: buffer containing service_name
 */
struct ndp_service_name {
	uint32_t service_name_len;
	uint8_t service_name[NAN_MAX_SERVICE_NAME_LEN];
};

/**
 * struct peer_nan_datapath_map  - mapping of NDP instances to peer to VDEV
 * @vdev_id: session id of the interface over which ndp is being created
 * @peer_ndi_mac_addr: peer NDI mac address
 * @num_active_ndp_sessions: number of active NDP sessions on the peer
 * @type: NDP end indication type
 * @reason_code: NDP end indication reason code
 * @ndp_instance_id: NDP instance ID
 */
struct peer_nan_datapath_map {
	uint32_t vdev_id;
	struct qdf_mac_addr peer_ndi_mac_addr;
	uint32_t num_active_ndp_sessions;
	enum nan_datapath_end_type type;
	enum nan_datapath_end_reason_code reason_code;
	uint32_t ndp_instance_id;
};

/**
 * struct nan_datapath_channel_info - ndp channel and channel bandwidth
 * @phymode: Channel phymode(wmi_channel_phymode) of the npd connection
 * @freq: channel freq in mhz of the ndp connection
 * @ch_width: channel width (wmi_channel_width) of the ndp connection
 * @nss: nss used for ndp connection
 * @mac_id: MAC ID associated with the NDP channel
 */
struct nan_datapath_channel_info {
	uint32_t phymode;
	uint32_t freq;
	uint32_t ch_width;
	uint32_t nss;
	uint8_t mac_id;
};

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
/**
 * struct nan_next_dw_info_event - NAN next discovery window info event
 * @vdev_id: vdev identifier
 * @channel_freq: Channel frequency in MHz
 */
struct nan_next_dw_info_event {
	uint32_t vdev_id;
	uint32_t channel_freq;
};

/**
 * struct nan_dfs_channel_availability_ind - NAN DFS channel availability event
 * @vdev_id: vdev identifier
 * @status: DFS channel availability status code;
 *          see WMI_NAN_DFS_CHANNEL_AVAILABILITY_STATUS_TYPE
 */
struct nan_dfs_channel_availability_ind {
	uint32_t vdev_id;
	uint32_t status;
};
#endif

#if defined(WLAN_FEATURE_NAN) && \
	(defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE) || \
	 defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE))
/**
 * struct nan_cluster_event - NAN cluster event information
 * @vdev_id: vdev identifier
 * @cluster_id: 6-byte cluster identifier (MAC address format)
 * @event_type: Type of cluster event (joined or started)
 */
struct nan_cluster_event {
	uint32_t vdev_id;
	uint8_t cluster_id[NAN_CLUSTER_ID_SIZE];
	uint32_t event_type;
};

#define NAN_CLUSTER_EVENT_JOINED  0
#define NAN_CLUSTER_EVENT_STARTED 1
#endif

#define NAN_CH_INFO_MAX_LEN \
	(NAN_CH_INFO_MAX_CHANNELS * sizeof(struct nan_datapath_channel_info))

/* NAN Local Schedule Constants */
#define NAN_MAX_SCHEDULE_SLOTS      32
#define NAN_MAX_CHANNELS            8
#define NAN_CHANNEL_ENTRY_MAX_LEN   255

/*
 * Wire size of a single NAN Channel Entry (Wi-Fi Aware Table 100). The
 * kernel enforces this exact length on NL80211_ATTR_NAN_CHANNEL_ENTRY via
 * NLA_POLICY_EXACT_LEN(6) before cfg80211_nan_channel.channel_entry is ever
 * populated, and target firmware's wmi_nan_channel.chan_entry_fields is a
 * fixed 6-byte field. Not a truncation length -- both ends of the pipe are
 * fixed-size by spec.
 */
#define NAN_CHANNEL_ENTRY_LEN       6

/**
 * struct nan_datapath_inf_create_req - ndi create request params
 * @transaction_id: unique identifier
 * @iface_name: interface name
 */
struct nan_datapath_inf_create_req {
	uint32_t transaction_id;
	char  iface_name[IFACE_NAME_SIZE];
};

/**
 * struct nan_datapath_inf_create_rsp - ndi create response params
 * @status: request status
 * @reason: reason if any
 */
struct nan_datapath_inf_create_rsp {
	uint32_t status;
	uint32_t reason;
};

/**
 * struct nan_datapath_inf_delete_rsp - ndi delete response params
 * @status: request status
 * @reason: reason if any
 */
struct nan_datapath_inf_delete_rsp {
	uint32_t status;
	uint32_t reason;
};

/**
 * struct ndp_additional_params - NDP parameters
 * @csid_cap: NAN Cipher Suite Capability field
 * @gtk: GTK protection is required for the NDP
 */
struct ndp_additional_params {
	uint32_t csid_cap;
	uint32_t gtk;
};

/**
 * struct nan_datapath_initiator_req - ndp initiator request params
 * @vdev: pointer to vdev object
 * @transaction_id: unique identifier
 * @channel: suggested channel for ndp creation
 * @channel_cfg: channel config, 0=no channel, 1=optional, 2=mandatory
 * @service_instance_id: Service identifier
 * @peer_discovery_mac_addr: Peer's discovery mac address
 * @self_ndi_mac_addr: self NDI mac address
 * @ndp_config: ndp configuration params
 * @ndp_info: ndp application info
 * @ncs_sk_type: indicates NCS_SK_128 or NCS_SK_256
 * @pmk: pairwise master key
 * @passphrase: passphrase
 * @service_name: service name
 * @is_ipv6_addr_present: indicates if following ipv6 address is valid
 * @ipv6_addr: ipv6 address address used by ndp
 * @ndp_add_params: NDP additional parameters
 */
struct nan_datapath_initiator_req {
	struct wlan_objmgr_vdev *vdev;
	uint32_t transaction_id;
	uint32_t channel;
	uint32_t channel_cfg;
	uint32_t service_instance_id;
	uint32_t ncs_sk_type;
	struct qdf_mac_addr peer_discovery_mac_addr;
	struct qdf_mac_addr self_ndi_mac_addr;
	struct nan_datapath_cfg ndp_config;
	struct nan_datapath_app_info ndp_info;
	struct nan_datapath_pmk pmk;
	struct ndp_passphrase passphrase;
	struct ndp_service_name service_name;
	bool is_ipv6_addr_present;
	uint8_t ipv6_addr[QDF_IPV6_ADDR_SIZE];
	struct ndp_additional_params ndp_add_params;
};

/**
 * struct nan_datapath_initiator_rsp - response event from FW
 * @vdev: pointer to vdev object
 * @transaction_id: unique identifier
 * @ndp_instance_id: locally created NDP instance ID
 * @status: status of the ndp request
 * @reason: reason for failure if any
 */
struct nan_datapath_initiator_rsp {
	struct wlan_objmgr_vdev *vdev;
	uint32_t transaction_id;
	uint32_t ndp_instance_id;
	uint32_t status;
	uint32_t reason;
};

/**
 * struct nan_datapath_responder_req - responder's response to ndp create
 * request
 * @vdev: pointer to vdev object
 * @transaction_id: unique identifier
 * @ndp_instance_id: locally created NDP instance ID
 * @ndp_rsp: response to the ndp create request
 * @ndp_config: ndp configuration params
 * @ndp_info: ndp application info
 * @pmk: pairwise master key
 * @ncs_sk_type: indicates NCS_SK_128 or NCS_SK_256
 * @passphrase: passphrase
 * @service_name: service name
 * @is_ipv6_addr_present: indicates if following ipv6 address is valid
 * @ipv6_addr: ipv6 address address used by ndp
 * @is_port_present: indicates if following port is valid
 * @port: port specified by for this NDP
 * @is_protocol_present: indicates if following protocol is valid
 * @protocol: protocol used by this NDP
 * @ndp_add_params: NDP additional parameters
 */
struct nan_datapath_responder_req {
	struct wlan_objmgr_vdev *vdev;
	uint32_t transaction_id;
	uint32_t ndp_instance_id;
	enum nan_datapath_response_code ndp_rsp;
	struct nan_datapath_cfg ndp_config;
	struct nan_datapath_app_info ndp_info;
	struct nan_datapath_pmk pmk;
	uint32_t ncs_sk_type;
	struct ndp_passphrase passphrase;
	struct ndp_service_name service_name;
	bool is_ipv6_addr_present;
	uint8_t ipv6_addr[QDF_IPV6_ADDR_SIZE];
	bool is_port_present;
	uint16_t port;
	bool is_protocol_present;
	uint8_t protocol;
	struct ndp_additional_params ndp_add_params;
};

/**
 * struct nan_datapath_responder_rsp - response to responder's request
 * @vdev: pointer to vdev object
 * @transaction_id: unique identifier
 * @status: command status
 * @reason: reason for failure if any
 * @peer_mac_addr: Peer's mac address
 * @create_peer: Flag to indicate to create peer
 */
struct nan_datapath_responder_rsp {
	struct wlan_objmgr_vdev *vdev;
	uint32_t transaction_id;
	uint32_t status;
	uint32_t reason;
	struct qdf_mac_addr peer_mac_addr;
	bool create_peer;
};

/**
 * struct nan_datapath_end_req - ndp end request
 * @vdev: pointer to vdev object
 * @transaction_id: unique transaction identifier
 * @num_ndp_instances: number of ndp instances to be terminated
 * @ndp_ids: array of ndp_instance_id to be terminated
 */
struct nan_datapath_end_req {
	struct wlan_objmgr_vdev *vdev;
	uint32_t transaction_id;
	uint32_t num_ndp_instances;
	uint32_t ndp_ids[NDP_NUM_INSTANCE_ID];
};

/**
 * struct nan_datapath_end_all_ndps - Datapath termination request to end all
 * NDPs on the given vdev
 * @vdev: pointer to vdev object
 */
struct nan_datapath_end_all_ndps {
	struct wlan_objmgr_vdev *vdev;
};

/**
 * struct nan_datapath_update_config - Datapath request to update config
 * @vdev: pointer to vdev object
 * @ndp_instance_id: locally created NDP instance ID
 * @latency_ms: latency in ms
 * @tput_mbps: throughput
 */

struct nan_datapath_update_config {
	struct wlan_objmgr_vdev *vdev;
	uint32_t ndp_instance_id;
	uint32_t latency_ms;
	uint32_t tput_mbps;
};

/**
 * enum nan_event_id_types - NAN event ID types
 * @nan_event_id_error_rsp: NAN event indicating error
 * @nan_event_id_enable_rsp: NAN Enable Response event ID
 * @nan_event_id_disable_ind: NAN Disable Indication event ID
 * @nan_event_id_generic_rsp: All remaining NAN events, treated as passthrough
 * @nan_event_id_de_ind: Discovery Engine event Indication
 * @nan_event_id_disable_rsp: NAN Disable Response event ID
 * @nan_event_id_cluster_started: NAN started new cluster event ID
 * @nan_event_id_cluster_joined: NAN joined existing cluster event ID
 * @nan_event_id_disc_service_rsp: NAN event indicating service discovery
 * @nan_event_id_disc_match: NAN event indicating service match
 * @nan_event_id_disc_service_req_terminated: NAN function delete event ID
 */
enum nan_event_id_types {
	nan_event_id_error_rsp = 0,
	nan_event_id_enable_rsp,
	nan_event_id_disable_ind,
	nan_event_id_generic_rsp,
	nan_event_id_de_ind,
	nan_event_id_disable_rsp,
	nan_event_id_cluster_started,
	nan_event_id_cluster_joined,
	nan_event_id_disc_service_rsp,
	nan_event_id_disc_match,
	nan_event_id_disc_service_req_terminated,
};

/**
 * struct nan_event_params - NAN event received from the Target
 * @psoc: Pointer to the psoc object
 * @evt_type: NAN Discovery event type
 * @is_nan_enable_success: Status from the NAN Enable Response event
 * @mac_id: MAC ID associated with NAN Discovery from NAN Enable Response event
 * @vdev_id: vdev id of the interface created for NAN discovery
 * @buf_len: Event buffer length
 * @nan_mac_addr: NAN MAC address which is randomized by target
 * @buf: Event buffer starts here
 */
struct nan_event_params {
	struct wlan_objmgr_psoc *psoc;
	enum nan_event_id_types evt_type;
	bool is_nan_enable_success;
	uint8_t mac_id;
	uint8_t vdev_id;
	uint32_t buf_len;
	struct qdf_mac_addr nan_mac_addr;
	/* Variable length, do not add anything after this */
	uint8_t buf[];
};

#define NAN_MSG_ID_DISABLE_INDICATION 26
/**
 * struct nan_msg_hdr - NAN msg header to be sent to userspace
 * @msg_version: NAN msg version
 * @msg_id: NAN message id
 * @reserved: Reserved for now to avoid padding
 *
 * 8-byte control message header used by NAN
 *
 */
struct nan_msg_hdr {
	uint16_t msg_version:4;
	uint16_t msg_id:12;
	uint16_t reserved[3];
};

#define NAN_STATUS_UNSUPPORTED_CONCURRENCY_NAN_DISABLED 12

/**
 * struct nan_disable_ind_msg - NAN disable ind params
 * @msg_hdr: NAN msg header
 * @reason: NAN disable reason, below are valid reasons for NAN disable ind
 *          NAN_STATUS_SUCCESS
 *          NAN_STATUS_UNSUPPORTED_CONCURRENCY_NAN_DISABLED
 * @reserved: Reserved for now to avoid padding
 */
struct nan_disable_ind_msg {
	struct nan_msg_hdr msg_hdr;
	uint16_t reason;
	uint16_t reserved;
};

/**
 * struct nan_msg_params - NAN request params
 * @request_data_len: request data length
 * @request_data: request data
 * @rtt_cap: indicate if responder/initiator role is supported
 * @disable_6g_nan: Disable NAN in 6Ghz
 */
struct nan_msg_params {
	uint16_t request_data_len;
	uint32_t rtt_cap;
	bool disable_6g_nan;
	/* Variable length, do not add anything after this */
	uint8_t request_data[];
};

/**
 * struct nan_generic_req - A NAN request for the Target
 * @psoc: Pointer to the psoc object
 * @params: NAN request structure containing message fr the Target
 */
struct nan_generic_req {
	struct wlan_objmgr_psoc *psoc;
	/* Variable length, do not add anything after this */
	struct nan_msg_params params;
};

/**
 * struct nan_disable_req - NAN request to disable NAN Discovery
 * @psoc: Pointer to the psoc object
 * @disable_2g_discovery: Flag for disabling Discovery in 2G band
 * @disable_5g_discovery: Flag for disabling Discovery in 5G band
 * @params: NAN request structure containing message for the target
 * @vdev_id: virtual device id
 */
struct nan_disable_req {
	struct wlan_objmgr_psoc *psoc;
	bool disable_2g_discovery;
	bool disable_5g_discovery;
	uint8_t vdev_id;
	/* Variable length, do not add anything after this */
	struct nan_msg_params params;
};

/**
 * struct nan_enable_req - NAN request to enable NAN Discovery
 * @psoc: Pointer to the psoc object
 * @social_chan_2g_freq: Social channel in 2G band for the NAN Discovery
 * @social_chan_5g_freq: Social channel in 5G band for the NAN Discovery
 * @pdev: Pointer to the pdev object
 * @vdev_id: vdev id
 * @nan_conf: internal nan configuration
 * @params: NAN request structure containing message for the target
 */
struct nan_enable_req {
	struct wlan_objmgr_psoc *psoc;
	uint32_t social_chan_2g_freq;
	uint32_t social_chan_5g_freq;
	struct wlan_objmgr_pdev *pdev;
#ifdef FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE
	uint8_t vdev_id;
	struct nan_conf nan_conf;
#endif
	/* Variable length, do not add anything after this */
	struct nan_msg_params params;
};

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
/**
 * struct nan_enable_rsp_params - nan enable response params
 * @vdev_id: virtual device id
 * @status: status
 * @mac_id: mac id
 *
 * Return: none
 */
struct nan_enable_rsp_params {
	uint32_t vdev_id;
	uint32_t status;
	uint32_t mac_id;
};
#endif
/**
 * struct nan_datapath_end_rsp_event  - firmware response to ndp end request
 * @vdev: pointer to vdev object
 * @transaction_id: unique identifier for the request
 * @status: status of operation
 * @reason: reason(opaque to host driver)
 */
struct nan_datapath_end_rsp_event {
	struct wlan_objmgr_vdev *vdev;
	uint32_t transaction_id;
	uint32_t status;
	uint32_t reason;
};

/**
 * struct nan_datapath_end_indication_event - ndp termination notification from
 * FW
 * @vdev: pointer to vdev object
 * @num_ndp_ids: number of NDP ids
 * @ndp_map: mapping of NDP instances to peer and vdev
 */
struct nan_datapath_end_indication_event {
	struct wlan_objmgr_vdev *vdev;
	uint32_t num_ndp_ids;
	struct peer_nan_datapath_map ndp_map[];
};

/**
 * struct nan_dump_msg - ndp logging message
 * @msg: msg received by FW
 * @data_len: data length
 *
 */
struct nan_dump_msg {
	uint8_t *msg;
	uint32_t data_len;
};

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
/**
 * struct nan_local_sched_channel - NAN schedule channel info
 * @freq: Channel frequency
 * @ch_width: Channel width
 * @center_freq1: Center frequency 1
 * @center_freq2: Center frequency 2
 * @channel_entry: Channel entry blob
 * @channel_entry_len: Length of channel entry
 * @rx_nss: RX spatial streams
 */
struct nan_local_sched_channel {
	uint32_t freq;
	uint32_t ch_width;
	uint32_t center_freq1;
	uint32_t center_freq2;
	uint8_t channel_entry[NAN_CHANNEL_ENTRY_MAX_LEN];
	uint32_t channel_entry_len;
	uint8_t rx_nss;
};

/**
 * struct nan_local_sched_params - NAN local schedule parameters
 * @vdev_id: VDEV ID
 * @psoc: PSOC object
 * @schedule: Schedule bitmap (timeslot -> channel index)
 * @num_channels: Number of channels
 * @ch: Array of channel definitions
 */
struct nan_local_sched_params {
	uint8_t vdev_id;
	struct wlan_objmgr_psoc *psoc;
	uint8_t schedule[NAN_MAX_SCHEDULE_SLOTS];
	uint8_t num_channels;
	struct nan_local_sched_channel ch[NAN_MAX_CHANNELS];
};

/**
 * struct nan_local_sched_rsp - NAN local schedule response
 * @psoc: PSOC object pointer
 * @vdev_id: VDEV ID
 * @status: Response status
 * @reason: Failure reason (if status != success)
 */
struct nan_local_sched_rsp {
	struct wlan_objmgr_psoc *psoc;
	uint8_t vdev_id;
	uint32_t status;
	uint32_t reason;
};

#define NAN_MAX_PEER_MAPS 2
#define NAN_INVALID_MAP_ID 0xff

/**
 * struct nan_peer_sched_map - NAN peer schedule map
 * @map_id: map ID of this schedule map
 * @schedule: a mapping of time slots to chandef indexes in the schedule's
 *	@nan_channels. Each slot lasts 16TUs. An unscheduled slot will be
 *	set to %NL80211_NAN_SCHED_NOT_AVAIL_SLOT.
 */
struct nan_peer_sched_map {
	uint8_t map_id;
	uint8_t schedule[NAN_MAX_SCHEDULE_SLOTS];
};

/**
 * struct nan_peer_sched_params - NAN peer schedule parameters
 * @vdev_id: vdev ID
 * @psoc: PSOC object
 * @peer_addr: MAC address of the peer
 * @seq_id: sequence ID of the peer schedule
 * @committed_dw: committed DW as published by the peer
 * @max_chan_switch: maximum channel switch time in microseconds
 * @ulw_size: number of bytes in @init_ulw
 * @num_channels: number of channel definitions in @nan_channels
 * @nan_channels: array of NAN channel definitions
 * @maps: array of peer schedule maps
 * @init_ulw: initial ULWs as published by the peer
 */
struct nan_peer_sched_params {
	uint8_t vdev_id;
	struct wlan_objmgr_psoc *psoc;
	struct qdf_mac_addr peer_addr;
	uint8_t seq_id;
	uint16_t committed_dw;
	uint16_t max_chan_switch;
	uint16_t ulw_size;
	uint8_t num_channels;
	struct nan_local_sched_channel nan_channels[NAN_MAX_CHANNELS];
	struct nan_peer_sched_map maps[NAN_MAX_PEER_MAPS];
	uint8_t init_ulw[]; /* Variable length array */
};

/**
 * struct nan_peer_sched_rsp - NAN peer schedule response
 * @psoc: PSOC object pointer
 * @vdev_id: VDEV ID
 * @status: Response status
 * @reason: Failure reason (if status != success)
 */
struct nan_peer_sched_rsp {
	struct wlan_objmgr_psoc *psoc;
	uint8_t vdev_id;
	uint32_t status;
};

/**
 * enum nan_peer_params_flags - NAN peer flags
 * @NAN_PEER_FLAG_PMF: Protected Management Frame
 * @NAN_PEER_FLAG_AUTHENTICATED: Authenticated
 * @NAN_PEER_FLAG_ASSOCIATED: Associated
 * @NAN_PEER_FLAG_AUTHORIZED: Authorized
 */
enum nan_peer_params_flags {
	NAN_PEER_FLAG_PMF           = 0x01,
	NAN_PEER_FLAG_AUTHENTICATED = 0x02,
	NAN_PEER_FLAG_ASSOCIATED    = 0x04,
	NAN_PEER_FLAG_AUTHORIZED    = 0x08,
};

/**
 * struct nan_peer_params_req - NAN peer parameters request
 * @vdev_id: vdev ID
 * @psoc: PSOC object
 * @peer_nmi_addr: NMI MAC address of the peer
 * @peer_ndi_mac_addr: NDI MAC address of the peer
 * @peer_flags: Flags to enable/disable features
 * @peer_cap_len: Length of peer capability
 * @peer_cap: Peer capability data
 */
struct nan_peer_params_req {
	uint8_t vdev_id;
	struct wlan_objmgr_psoc *psoc;
	struct qdf_mac_addr peer_nmi_addr;
	struct qdf_mac_addr peer_ndi_mac_addr;
	uint32_t peer_flags;
	uint32_t peer_cap_len;
	uint8_t peer_cap[]; /* Variable length array */
};

/**
 * struct nan_peer_params_rsp - NAN peer parameters response
 * @psoc: PSOC object pointer
 * @vdev_id: VDEV ID
 * @status: Response status
 */
struct nan_peer_params_rsp {
	struct wlan_objmgr_psoc *psoc;
	uint8_t vdev_id;
	uint32_t status;
};

/**
 * struct nan_del_sta_params - NAN delete station parameters
 * @vdev_id: VDEV ID
 * @psoc: PSOC object
 * @peer_addr: MAC address of the peer to delete
 */
struct nan_del_sta_params {
	uint8_t vdev_id;
	struct wlan_objmgr_psoc *psoc;
	struct qdf_mac_addr peer_addr;
};
#endif

/**
 * struct nan_pasn_peer_req - A NAN PASN peer request for the Target
 * @psoc: Pointer to the psoc object
 * @peer_addr: peer mac address
 * @vdev_id: vdev id
 */
struct nan_pasn_peer_req {
	struct wlan_objmgr_psoc *psoc;
	struct qdf_mac_addr peer_addr;
	uint8_t vdev_id;
};

/**
 * struct nan_datapath_confirm_event - ndp confirmation event from FW
 * @vdev: pointer to vdev object
 * @ndp_instance_id: ndp instance id for which confirm is being generated
 * @reason_code : reason code(opaque to driver)
 * @num_active_ndps_on_peer: number of ndp instances on peer
 * @peer_ndi_mac_addr: peer NDI mac address
 * @rsp_code: ndp response code
 * @num_channels: num channels
 * @ch: channel info struct array
 * @ndp_info: ndp application info
 * @is_ipv6_addr_present: indicates if following ipv6 address is valid
 * @ipv6_addr: ipv6 address address used by ndp
 * @is_port_present: indicates if following port is valid
 * @port: port specified by for this NDP
 * @is_protocol_present: indicates if following protocol is valid
 * @protocol: protocol used by this NDP
 */
struct nan_datapath_confirm_event {
	struct wlan_objmgr_vdev *vdev;
	uint32_t ndp_instance_id;
	uint32_t reason_code;
	uint32_t num_active_ndps_on_peer;
	struct qdf_mac_addr peer_ndi_mac_addr;
	enum nan_datapath_response_code rsp_code;
	uint32_t num_channels;
	struct nan_datapath_channel_info ch[NAN_CH_INFO_MAX_CHANNELS];
	struct nan_datapath_app_info ndp_info;
	bool is_ipv6_addr_present;
	uint8_t ipv6_addr[QDF_IPV6_ADDR_SIZE];
	bool is_port_present;
	uint16_t port;
	bool is_protocol_present;
	uint8_t protocol;
};

/**
 * struct nan_datapath_indication_event - create ndp indication on the responder
 * @vdev: pointer to vdev object
 * @service_instance_id: Service identifier
 * @peer_discovery_mac_addr: Peer's discovery mac address
 * @peer_mac_addr: Peer's NDI mac address
 * @ndp_initiator_mac_addr: NDI mac address of the peer initiating NDP
 * @ndp_instance_id: locally created NDP instance ID
 * @role: self role for NDP
 * @policy: accept policy configured by the upper layer
 * @ndp_config: ndp configuration params
 * @ndp_info: ndp application info
 * @ncs_sk_type: indicates NCS_SK_128 or NCS_SK_256
 * @scid: security context identifier
 * @is_ipv6_addr_present: indicates if following ipv6 address is valid
 * @ipv6_addr: ipv6 address address used by ndp
 * @is_service_id_present: indicates if service id is present
 * @service_id: NDP service id
 * @ndp_add_params: NDP additional parameters
 */
struct nan_datapath_indication_event {
	struct wlan_objmgr_vdev *vdev;
	uint32_t service_instance_id;
	struct qdf_mac_addr peer_discovery_mac_addr;
	struct qdf_mac_addr peer_mac_addr;
	uint32_t ndp_instance_id;
	enum nan_datapath_self_role role;
	enum nan_datapath_accept_policy policy;
	struct nan_datapath_cfg ndp_config;
	struct nan_datapath_app_info ndp_info;
	uint32_t ncs_sk_type;
	struct nan_datapath_scid scid;
	bool is_ipv6_addr_present;
	uint8_t ipv6_addr[QDF_IPV6_ADDR_SIZE];
	bool is_service_id_present;
	uint8_t service_id[NDP_SERVICE_ID_LEN];
	struct ndp_additional_params ndp_add_params;
};

/**
 * struct nan_datapath_peer_ind - ndp peer indication
 * @peer_mac_addr: peer mac address
 * @sta_id: station id
 *
 */
struct nan_datapath_peer_ind {
	struct qdf_mac_addr peer_mac_addr;
	uint16_t sta_id;
};

/**
 * struct nan_datapath_sch_update_event - ndp schedule update indication
 * @vdev: vdev schedule update was received
 * @peer_addr: peer for which schedule update was received
 * @flags: reason for sch update (opaque to driver)
 * @num_channels: num of channels
 * @num_ndp_instances: num of ndp instances
 * @ch: channel info array
 * @ndp_instances: array of ndp instances
 */
struct nan_datapath_sch_update_event {
	struct wlan_objmgr_vdev *vdev;
	struct qdf_mac_addr peer_addr;
	uint32_t flags;
	uint32_t num_channels;
	uint32_t num_ndp_instances;
	struct nan_datapath_channel_info ch[NAN_CH_INFO_MAX_CHANNELS];
	uint32_t ndp_instances[NDP_NUM_INSTANCE_ID];
};

/**
 * struct nan_ndp_channel_info_event - NDP channel info event parameters
 * @vdev: vdev associated with the NDP
 * @peer_ndi_mac_addr: peer NDI MAC address
 * @num_channels: number of channels
 * @ch: channel info array
 */
struct nan_ndp_channel_info_event {
	struct wlan_objmgr_vdev *vdev;
	struct qdf_mac_addr peer_ndi_mac_addr;
	uint32_t num_channels;
	struct nan_datapath_channel_info ch[NAN_CH_INFO_MAX_CHANNELS];
};

/**
 * struct nan_datapath_host_event - ndp host event parameters
 * @vdev: vdev obj associated with the ndp
 * @ndp_termination_in_progress: flag that indicates whether NDPs associated
 * with the given vdev are being terminated
 */
struct nan_datapath_host_event {
	struct wlan_objmgr_vdev *vdev;
	bool ndp_termination_in_progress;
};

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE)
/**
 * enum nan_function_type - NAN function type
 * @NAN_FUNC_TYPE_PUBLISH: Publish function
 * @NAN_FUNC_TYPE_SUBSCRIBE: Subscribe function
 * @NAN_FUNC_TYPE_FOLLOW_UP: Follow-up function
 * @NAN_FUNC_TYPE_MAX: Max value for boundary checking
 *
 * Maps to nl80211_nan_function_type in kernel
 */
enum nan_function_type {
	NAN_FUNC_TYPE_PUBLISH = 0,
	NAN_FUNC_TYPE_SUBSCRIBE = 1,
	NAN_FUNC_TYPE_FOLLOW_UP = 2,
	NAN_FUNC_TYPE_MAX = 3
};

/**
 * enum nan_func_publish_type - NAN publish transmission type
 * @NAN_FUNC_PUBLISH_TYPE_UNSOLICITED: Unsolicited transmission
 * @NAN_FUNC_PUBLISH_TYPE_SOLICITED: Solicited transmission
 * @NAN_FUNC_PUBLISH_TYPE_UNSOLICITED_SOLICITED: Both unsolicited and solicited
 * @NAN_FUNC_PUBLISH_TYPE_MAX: Max value for boundary checking
 *
 * Maps to nl80211_nan_publish_type in kernel
 */
enum nan_func_publish_type {
	NAN_FUNC_PUBLISH_TYPE_UNSOLICITED = 0,
	NAN_FUNC_PUBLISH_TYPE_SOLICITED = 1,
	NAN_FUNC_PUBLISH_TYPE_UNSOLICITED_SOLICITED = 2,
	NAN_FUNC_PUBLISH_TYPE_MAX = 3
};

/**
 * struct nan_func_filter - NAN function Rx/Tx filter
 * @filter: Pointer to filter content (allocated)
 * @len: Length of filter in bytes
 *
 * Maps to cfg80211_nan_func_filter in kernel. Each filter is a byte pattern
 * used for matching service discovery frames.
 */
struct nan_func_filter {
	uint8_t *filter;
	uint8_t len;
};

/**
 * struct nan_add_func_params - Internal NAN discovery function parameters
 * @type: Function type (PUBLISH/SUBSCRIBE/FOLLOW_UP)
 * @service_id: 6-byte service identifier for matching
 * @instance_id: Unique function identifier (1-255)
 * @publish_type: Solicited or unsolicited publication
 * @close_range: Restrict discovery to close proximity devices
 * @publish_bcast: Publish in broadcast vs unicast beacons
 * @subscribe_active: Active (query) vs passive (listen) subscribe
 * @followup_id: Local function instance ID for follow-up
 * @followup_reqid: Peer requestor instance ID from match event
 * @followup_dest: Peer MAC address for follow-up message
 * @ttl: Time-to-live in DW intervals (0=infinite)
 * @serv_spec_info: Application-defined service data
 * @serv_spec_info_len: Length of service-specific info
 * @srf_include: SRF is whitelist (true) or blacklist
 * @srf_bf: Bloom filter for MAC filtering
 * @srf_bf_len: Bloom filter length in bytes
 * @srf_bf_idx: Bloom filter index identifier
 * @srf_macs: Explicit MAC address array
 * @srf_num_macs: Number of MAC addresses in array
 * @rx_filters: Flat byte buffer of RX match filters, each encoded as
 *              [len (1 byte)][filter data (len bytes)]
 * @rx_filters_len: Total byte length of rx_filters buffer
 * @tx_filters: Flat byte buffer of TX match filters, each encoded as
 *              [len (1 byte)][filter data (len bytes)]
 * @tx_filters_len: Total byte length of tx_filters buffer
 * @sdea_ctrl: SDEA control field bitmask (Bit 2: Data Path Required,
 *             Bit 6: Security Required, Bit 10: GTK Required)
 * @pairing_bootstrap_methods: Bitmap of supported NAN pairing bootstrap methods
 * @cipher_suites: Array of NAN cipher suite IDs
 * @num_cipher_suites: Number of entries in cipher_suites array
 * @gtk_required: GTK/IGTK/BIGTK protection required for group-addressed frames
 * @nd_pmk: Pre-shared NAN Data Path PMK (32 bytes)
 * @nd_pmk_set: If true, nd_pmk contains valid pre-shared ND-PMK
 * @pairing_setup: Service supports NAN pairing setup
 * @pairing_cache: Service supports NAN pairing caching
 * @pairing_verify: Service supports NAN pairing verification using cached NPK
 * @vdev_id: Virtual device ID for WMI commands
 * @cookie: unique NAN function identifier
 * @psoc: psoc object reference (must be released)
 * @extra_nan_attrs: extra NAN attrs in ieee80211 protocol byte order
 * @extra_nan_attrs_len: number of valid bytes in extra_nan_attrs
 */
struct nan_add_func_params {
	enum nan_function_type type;
	uint8_t service_id[NDP_SERVICE_ID_LEN];
	uint8_t instance_id;
	enum nan_func_publish_type publish_type;
	bool close_range;
	bool publish_bcast;
	bool subscribe_active;
	uint8_t followup_id;
	uint8_t followup_reqid;
	struct qdf_mac_addr followup_dest;
	uint32_t ttl;
	uint8_t *serv_spec_info;
	uint8_t serv_spec_info_len;
	bool srf_include;
	uint8_t *srf_bf;
	uint8_t srf_bf_len;
	uint8_t srf_bf_idx;
	uint8_t *srf_macs;
	uint8_t srf_num_macs;
	uint8_t *rx_filters;
	uint32_t rx_filters_len;
	uint8_t *tx_filters;
	uint32_t tx_filters_len;
	uint16_t sdea_ctrl;
	uint16_t pairing_bootstrap_methods;
	uint32_t *cipher_suites;
	uint8_t num_cipher_suites;
	bool gtk_required;
	uint8_t nd_pmk[NDP_PMK_LEN];
	bool nd_pmk_set;
	bool pairing_setup;
	bool pairing_cache;
	bool pairing_verify;
	uint8_t vdev_id;
	uint64_t cookie;
	struct wlan_objmgr_psoc *psoc;
	uint8_t *extra_nan_attrs;
	uint32_t extra_nan_attrs_len;
};
#endif

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE)
/**
 * struct nan_del_func_params - Parameters for deleting a NAN discovery function
 * @psoc: PSOC object reference
 * @cookie: kernel cookie identifying the function (for logging)
 * @instance_id: firmware-assigned instance ID to cancel
 * @type: function type (NAN_FUNC_TYPE_PUBLISH or NAN_FUNC_TYPE_SUBSCRIBE)
 * @vdev_id: vdev ID
 */
struct nan_del_func_params {
	struct wlan_objmgr_psoc *psoc;
	uint64_t cookie;
	uint8_t instance_id;
	enum nan_function_type type;
	uint8_t vdev_id;
};
#endif

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE)
/**
 * struct nan_disc_service_rsp_event - NAN discovery service response event
 * @vdev_id: vdev ID
 * @instance_id: FW-assigned instance ID (1-255)
 * @status: Response status (0 = success)
 * @cookie: Unique identifier for the function
 *
 * This structure is populated by WMI layer and used by NAN core layer.
 * NAN core layer should NEVER access WMI structures directly.
 */
struct nan_disc_service_rsp_event {
	uint32_t vdev_id;
	uint32_t instance_id;
	uint32_t status;
	uint64_t cookie;
};

/**
 * struct nan_disc_match_event - NAN discovery match event
 * @vdev_id: vdev ID
 * @cookie: Cookie from service response
 * @inst_id: Local instance ID
 * @peer_inst_id: Peer instance ID
 * @type: Match type (PUBLISH/SUBSCRIBE/FOLLOW_UP)
 * @sdea_ctrl: SDEA control field
 * @bootstrap_methods: Pairing bootstrap methods bitmap
 * @num_cipher_suites: Number of cipher suites
 * @data_path: Data path required flag
 * @gtk_required: GTK protection required flag
 * @pairing_setup: Pairing setup support flag
 * @pairing_cache: Pairing cache support flag
 * @pairing_verify: Pairing verify support flag
 * @rssi: RSSI in dBm
 * @rssi_valid: RSSI validity flag
 * @peer_addr: Peer NMI MAC address
 * @service_id: Service ID (6 bytes)
 * @serv_spec_info_len: Service specific info length
 * @serv_spec_info: Service specific info
 * @cipher_suites: Array of cipher suite IDs
 * @scid_len: SCID length
 * @scid: Secure context ID
 * @extra_info_len: Extended SSI length
 * @extra_info: Extended service specific info
 * @ies_len: IEs blob length
 * @ies: Raw IEs blob
 *
 */
struct nan_disc_match_event {
	uint32_t vdev_id;
	uint64_t cookie;
	uint32_t inst_id;
	uint32_t peer_inst_id;
	uint32_t type;
	uint32_t sdea_ctrl;
	uint32_t bootstrap_methods;
	uint32_t num_cipher_suites;
	uint32_t data_path;
	uint32_t gtk_required;
	uint32_t pairing_setup;
	uint32_t pairing_cache;
	uint32_t pairing_verify;
	int32_t  rssi;
	uint32_t rssi_valid;
	struct qdf_mac_addr peer_addr;
	uint8_t service_id[NDP_SERVICE_ID_LEN];
	uint32_t serv_spec_info_len;
	uint8_t *serv_spec_info;
	uint32_t *cipher_suites;
	uint32_t scid_len;
	uint8_t *scid;
	uint32_t extra_info_len;
	uint8_t *extra_info;
	uint32_t ies_len;
	uint8_t *ies;
};
#endif

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE)
/**
 * enum nan_disc_svc_req_term_reason - termination reason for a NAN disc service
 * @NAN_DISC_SVC_REQ_TERM_REASON_USER_REQUEST: cancelled by user
 * @NAN_DISC_SVC_REQ_TERM_REASON_TTL_EXPIRED:  TTL timer fired
 * @NAN_DISC_SVC_REQ_TERM_REASON_ERROR:        firmware error
 */
enum nan_disc_svc_req_term_reason {
	NAN_DISC_SVC_REQ_TERM_REASON_USER_REQUEST = 0,
	NAN_DISC_SVC_REQ_TERM_REASON_TTL_EXPIRED  = 1,
	NAN_DISC_SVC_REQ_TERM_REASON_ERROR        = 2,
};

/**
 * struct nan_disc_req_terminated_event
 * @vdev_id: vdev the service was registered on
 * @cookie: opaque cookie assigned by FW in service response
 * @instance_id: instance ID of the terminated function (1-255)
 * @service_req_type: request type (publish=1, subscribe=2)
 * @reason: termination reason
 */
struct nan_disc_req_terminated_event {
	uint32_t vdev_id;
	uint64_t cookie;
	uint32_t instance_id;
	uint32_t service_req_type;
	enum nan_disc_svc_req_term_reason reason;
};
#endif

/**
 * struct nan_pasn_peer_ops - structure of pasn peer for nan component
 * @nan_pasn_peer_create_cb: callback to send pasn peer create request
 * @nan_pasn_peer_delete_cb: callback to send pasn peer delete request
 * @nan_pasn_peer_delete_all_cb: callback to send pasn peer delete all request
 * @nan_pasn_peer_delete_all_complete_cb: callback to when pasn peer delete all
 * response received.
 */
struct nan_pasn_peer_ops {
	QDF_STATUS (*nan_pasn_peer_create_cb)(struct wlan_objmgr_psoc *psoc,
					      struct qdf_mac_addr *peer_addr,
					      uint8_t vdev_id,
					      uint8_t pasn_peer_msg_type);
	QDF_STATUS (*nan_pasn_peer_delete_cb)(struct wlan_objmgr_psoc *psoc,
					      uint8_t vdev_id,
					      struct qdf_mac_addr *peer_addr,
					      uint8_t pasn_peer_msg_type,
					      bool objmgr_peer_delete);
	QDF_STATUS (*nan_pasn_peer_delete_all_cb)(
						struct wlan_objmgr_vdev *vdev);
	QDF_STATUS (*nan_pasn_peer_delete_all_complete_cb)(
						struct wlan_objmgr_vdev *vdev);
};

/**
 * struct nan_callbacks - struct containing callback to non-converged driver
 * @os_if_nan_event_handler: OS IF Callback for handling NAN Discovery events
 * @os_if_ndp_event_handler: OS IF Callback for handling NAN Datapath events
 * @os_if_nan_next_dw_notif_handler: OS IF Callback for NAN next DW notification
 * @nan_vdev_destroy_cb: Callback to handle NAN vdev deletion
 * @os_if_nan_dfs_channel_availability_handler: OS IF Callback for NAN DFS
 *     channel availability indication
 * @os_if_nan_cluster_event_handler: OS IF Callback for NAN cluster notification
 * @ucfg_nan_request_process_cb: Callback to indicate NAN enable/disable
 * request processing is complete
 * @ndi_open: HDD callback for creating the NAN Datapath Interface
 * @ndi_start: HDD callback for starting the NAN Datapath Interface
 * @ndi_set_mode: HDD callback for setting the adapter mode to NDI
 * @ndi_close: HDD callback for closing the NAN Datapath Interface
 * @ndi_delete: HDD callback for deleting the NAN Datapath Interface
 * @drv_ndi_create_rsp_handler: HDD callback for handling NDI interface creation
 * @drv_ndi_delete_rsp_handler: HDD callback for handling NDI interface deletion
 * @new_peer_ind: HDD callback for handling new NDP peer
 * @add_ndi_peer: LIM callback for adding NDP peer
 * @peer_departed_ind: HDD callback for handling departing of NDP peer
 * @ndp_delete_peers: LIM callback for deleting NDP peer
 * @delete_peers_by_addr: LIM callback for deleting peer by MAC address
 * @update_ndi_conn: WMA callback to update NDI's connection info
 * @nan_concurrency_update: Callback to handle nan concurrency
 * @set_mc_list: HDD callback to set multicast peer list
 * @nan_sr_concurrency_update: Callback to handle nan SR(Spatial Reuse)
 * @pasn_peer_ops: structure contains the callbacks for pasn peer
 * concurrency
 * @ndp_update_peer_bw: HDD callback to update peer bandwidth
 * @os_if_nan_disc_match_ind: Callback to send match event to userspace
 */
struct nan_callbacks {
	/* callback to os_if layer from umac */
	void (*os_if_nan_event_handler)(struct nan_event_params *nan_event);
	void (*os_if_ndp_event_handler)(struct wlan_objmgr_psoc *psoc,
					struct wlan_objmgr_vdev *vdev,
					uint32_t type, void *msg);
#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
	void (*os_if_nan_next_dw_notif_handler)(struct wlan_objmgr_vdev *vdev,
						struct nan_next_dw_info_event *event);
	void (*nan_vdev_destroy_cb)(struct wlan_objmgr_psoc *psoc);
	void (*os_if_nan_dfs_channel_availability_handler)(
			struct wlan_objmgr_vdev *vdev,
			struct nan_dfs_channel_availability_ind *event);
#endif
#if defined(WLAN_FEATURE_NAN) && \
	(defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE) || \
	 defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE))
	void (*os_if_nan_cluster_event_handler)(struct wlan_objmgr_vdev *vdev,
						struct nan_cluster_event *event);
#endif
	void (*ucfg_nan_request_process_cb)(void *cookie);
	int (*ndi_open)(const char *iface_name, bool is_add_virtual_iface);
	int (*ndi_set_mode)(const char *iface_name);
	int (*ndi_start)(const char *iface_name, uint16_t);
	void (*ndi_close)(uint8_t);
	int (*ndi_delete)(uint8_t, const char *iface_name, uint16_t transaction_id);
	void (*drv_ndi_create_rsp_handler)
				(uint8_t, struct nan_datapath_inf_create_rsp *);
	void (*drv_ndi_delete_rsp_handler)(uint8_t);
	int (*new_peer_ind)(uint8_t, uint16_t, struct qdf_mac_addr *, bool);
	QDF_STATUS (*add_ndi_peer)(uint32_t, struct qdf_mac_addr);
	void (*peer_departed_ind)(uint8_t, uint16_t, struct qdf_mac_addr *,
				  bool);
	void (*ndp_delete_peers)(struct peer_nan_datapath_map*, uint8_t);
	void (*delete_peers_by_addr)(uint8_t, struct qdf_mac_addr);
	QDF_STATUS (*update_ndi_conn)(uint8_t vdev_id,
				      struct nan_datapath_channel_info
								    *chan_info);
	void (*nan_concurrency_update)(void);
	void (*set_mc_list)(struct wlan_objmgr_vdev *vdev);
#ifdef WLAN_FEATURE_SR
	void (*nan_sr_concurrency_update)(struct nan_event_params *nan_evt);
#endif
	struct nan_pasn_peer_ops pasn_peer_ops;
#ifdef NDP_TX_BW_FLOW_CTRL
	void (*ndp_update_peer_bw)(uint8_t, struct qdf_mac_addr *,
				   enum phy_ch_width);
#endif
#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE)
	void (*os_if_nan_disc_match_ind)(struct wlan_objmgr_vdev *vdev,
					 struct nan_disc_match_event *match);
#endif
};

/**
 * struct wlan_nan_tx_ops - structure of tx function pointers for nan component
 * @nan_discovery_req_tx: Msg handler for TX operations for the NAN Discovery
 * @nan_datapath_req_tx: Msg handler for TX operations for the NAN Datapath
 */
struct wlan_nan_tx_ops {
	QDF_STATUS (*nan_discovery_req_tx)(void *nan_req, uint32_t req_type);
	QDF_STATUS (*nan_datapath_req_tx)(void *req, uint32_t req_id);
};

/**
 * struct wlan_nan_rx_ops - structure of rx function pointers for nan component
 * @nan_discovery_event_rx: Evt handler for RX operations for the NAN Discovery
 * @nan_datapath_event_rx: Evt handler for RX operations for the NAN Datapath
 */
struct wlan_nan_rx_ops {
	QDF_STATUS (*nan_discovery_event_rx)(struct scheduler_msg *event);
	QDF_STATUS (*nan_datapath_event_rx)(struct scheduler_msg *event);
};

/**
 * struct nan_tgt_caps - NAN Target capabilities
 * @nan_conc_control: Target supports disabling NAN Discovery from host
 *		      so that host is able to handle(disable) NAN
 *		      concurrencies.
 * @nan_dbs_supported: Target supports NAN Discovery with DBS
 * @ndi_dbs_supported: Target supports NAN Datapath with DBS
 * @nan_sap_supported: Target supports NAN Discovery with SAP concurrency
 * @ndi_sap_supported: Target supports NAN Datapath with SAP concurrency
 * @nan_vdev_allowed: Allow separate vdev creation for NAN discovery
 * @sta_nan_ndi_ndi_allowed: 4 port concurrency of STA+NAN+NDI+NDI is supported
 * @ndi_txbf_supported: Target supports NAN Datapath with TX beamforming
 * by Fw or not.
 * @mlo_sta_nan_ndi_allowed: MLO STA + NAN + NDI concurrency is supported
 * @nan_pairing_peer_create_cap: create NAN pairing peer in host when it is true
 * @sta_sap_ndp_support: supports STA + SAP + NDP
 * @sta_p2p_ndp_conc: Target supports STA+P2P+NAN+NDP concurrency
 * @caps: uint32_t to dump the capabilities
 */
struct nan_tgt_caps {
	union  {
		struct {
			uint32_t nan_conc_control:1;
			uint32_t nan_dbs_supported:1;
			uint32_t ndi_dbs_supported:1;
			uint32_t nan_sap_supported:1;
			uint32_t ndi_sap_supported:1;
			uint32_t nan_vdev_allowed:1;
			uint32_t sta_nan_ndi_ndi_allowed:1;
			uint32_t ndi_txbf_supported:1;
#ifdef WLAN_FEATURE_11BE_MLO
			uint32_t mlo_sta_nan_ndi_allowed:1;
#endif
			uint32_t nan_pairing_peer_create_cap:1;
			uint32_t sta_sap_ndp_support:1;
			uint32_t sta_p2p_ndp_conc:1;
		};
		uint32_t caps;
	};
};

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
/**
 * struct nan_capabilities - NAN capabilities
 *
 * This structure describes the NAN capabilities
 *
 * @flags: NAN capabilities flags, see &enum wiphy_nan_flags
 * @op_mode: NAN operation mode, as defined in Wi-Fi Aware (TM) specification
 *     Table 81.
 * @n_antennas: number of antennas supported by the device for Tx/Rx. Lower
 *     nibble indicates the number of TX antennas and upper nibble indicates the
 *     number of RX antennas. Value 0 indicates the information is not
 *     available.
 * @max_channel_switch_time: maximum channel switch time in milliseconds.
 * @dev_capabilities: NAN device capabilities as defined in Wi-Fi Aware (TM)
 *     specification Table 79 (Capabilities field).
 */
struct nan_capabilities {
	u32 flags;
	u8 op_mode;
	u8 n_antennas;
	u16 max_channel_switch_time;
	u8 dev_capabilities;
} qdf_packed;

/* Max bytes cached for the packed EHT Supported MCS and NSS Set field */
#define NAN_EHT_MCS_NSS_MAX_LEN  16

/**
 * struct nan_phy_caps - NAN PHY capability intersection result (HT/VHT/HE/EHT)
 * @ht_supported: whether HT is supported for NAN
 * @ht_ldpc: HT RX LDPC supported
 * @ht_sgi_20: HT short GI for 20 MHz supported
 * @ht_sgi_40: HT short GI for 40 MHz supported
 * @ht_rx_stbc: HT RX STBC supported
 * @ht_tx_stbc: HT TX STBC supported
 * @ht_mpdu_density: effective HT MPDU density in microseconds
 * @vht_supported: whether VHT is supported for NAN
 * @vht_short_gi_80: VHT short GI for 80 MHz supported
 * @vht_short_gi_160: VHT short GI for 160 MHz supported
 * @vht_rx_ldpc: VHT RX LDPC supported
 * @vht_tx_stbc: VHT TX STBC supported
 * @vht_rx_stbc: VHT RX STBC supported
 * @vht_su_bformer: VHT SU beamformer supported
 * @vht_su_bformee: VHT SU beamformee supported
 * @vht_rx_mcs_map: VHT RX MCS map, 2 bits per NSS as per VHT Capabilities IE
 * @vht_tx_mcs_map: VHT TX MCS map, 2 bits per NSS as per VHT Capabilities IE
 * @he_supported: whether HE is supported for NAN
 * @he_mac_cap_info: packed HE MAC capability bytes, as in the HE
 *     Capabilities element (mirrors ieee80211_he_cap_elem.mac_cap_info)
 * @he_phy_cap_info: packed HE PHY capability bytes, as in the HE
 *     Capabilities element (mirrors ieee80211_he_cap_elem.phy_cap_info)
 * @he_rx_mcs_map_lt_80: HE RX MCS map for <80 MHz, 2 bits per NSS
 * @he_tx_mcs_map_lt_80: HE TX MCS map for <80 MHz, 2 bits per NSS
 * @he_rx_mcs_map_160: HE RX MCS map for 160 MHz, 2 bits per NSS
 * @he_tx_mcs_map_160: HE TX MCS map for 160 MHz, 2 bits per NSS
 * @he_rx_mcs_map_80p80: HE RX MCS map for 80+80 MHz, 2 bits per NSS
 * @he_tx_mcs_map_80p80: HE TX MCS map for 80+80 MHz, 2 bits per NSS
 * @eht_supported: whether EHT is supported for NAN
 * @eht_mac_cap_info: packed EHT MAC capability bytes, as in the EHT
 *     Capabilities element (mirrors ieee80211_eht_cap_elem_fixed.mac_cap_info)
 * @eht_phy_cap_info: packed EHT PHY capability bytes, as in the EHT
 *     Capabilities element (mirrors ieee80211_eht_cap_elem_fixed.phy_cap_info)
 * @eht_mcs_nss_supp: packed EHT Supported MCS and NSS Set bytes, as in the
 *     EHT Capabilities element (mirrors ieee80211_eht_mcs_nss_supp)
 * @eht_mcs_nss_supp_len: number of valid bytes in @eht_mcs_nss_supp
 *
 * OS-agnostic representation of the HT/VHT/HE/EHT capability bits relevant
 * to NAN, after intersecting FW-effective target capability with NAN band
 * enablement. HDD renders this into kernel-facing
 * ieee80211_sta_ht_cap/vht_cap/he_cap/eht_cap structures.
 */
struct nan_phy_caps {
	bool ht_supported;
	bool ht_ldpc;
	bool ht_sgi_20;
	bool ht_sgi_40;
	bool ht_rx_stbc;
	bool ht_tx_stbc;
	uint32_t ht_mpdu_density;

	bool vht_supported;
	bool vht_short_gi_80;
	bool vht_short_gi_160;
	bool vht_rx_ldpc;
	bool vht_tx_stbc;
	bool vht_rx_stbc;
	bool vht_su_bformer;
	bool vht_su_bformee;
	uint16_t vht_rx_mcs_map;
	uint16_t vht_tx_mcs_map;

#ifdef WLAN_FEATURE_11AX
	bool he_supported;
	uint8_t he_mac_cap_info[6];
	uint8_t he_phy_cap_info[11];
	uint16_t he_rx_mcs_map_lt_80;
	uint16_t he_tx_mcs_map_lt_80;
	uint16_t he_rx_mcs_map_160;
	uint16_t he_tx_mcs_map_160;
	uint16_t he_rx_mcs_map_80p80;
	uint16_t he_tx_mcs_map_80p80;

#ifdef WLAN_FEATURE_11BE
	bool eht_supported;
	uint8_t eht_mac_cap_info[2];
	uint8_t eht_phy_cap_info[9];
	uint8_t eht_mcs_nss_supp[NAN_EHT_MCS_NSS_MAX_LEN];
	uint32_t eht_mcs_nss_supp_len;
#endif
#endif
};
#endif /* WLAN_FEATURE_NAN && FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE */
#endif /* _NAN_PUBLIC_STRUCTS_H_ */
