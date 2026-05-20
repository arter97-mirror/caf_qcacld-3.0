/*
 * Copyright (c) 2012-2021 The Linux Foundation. All rights reserved.
 * Copyright (c) 2022,2024-2025 Qualcomm Innovation Center, Inc. All rights reserved.
 * Copyright (c) 2026 Qualcomm Technologies, Inc. and/or its subsidiaries.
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
 * DOC: declares nan component os interface APIs
 */

#ifndef _OS_IF_NAN_H_
#define _OS_IF_NAN_H_

#include "qdf_types.h"
#ifdef WLAN_FEATURE_NAN
#include "nan_public_structs.h"
#include "nan_ucfg_api.h"
#include "qca_vendor.h"
#include <wlan_cp_stats_chipset_stats.h>

/* QCA_NL80211_VENDOR_SUBCMD_NAN_EXT policy */
extern const struct nla_policy nan_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NAN_PARAMS_MAX + 1];

/* QCA_NL80211_VENDOR_SUBCMD_NDP policy */
extern const struct nla_policy vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_PARAMS_MAX + 1];

/**
 * struct ndi_find_vdev_filter - find vdev filter object. this can be extended
 * @ifname:           interface name of vdev
 * @found_vdev:       found vdev object matching one or more of above params
 */
struct ndi_find_vdev_filter {
	const char *ifname;
	struct wlan_objmgr_vdev *found_vdev;
};

/**
 * os_if_nan_process_ndp_cmd: os_if api to handle nan request message
 * @psoc: pointer to psoc object
 * @data: request data. contains vendor cmd tlvs
 * @data_len: length of data
 * @is_ndp_allowed: Indicates whether to allow NDP creation.
 *		    NDI creation is always allowed.
 * @wdev: Wireless device structure pointer
 *
 * Return: status of operation
 */
int os_if_nan_process_ndp_cmd(struct wlan_objmgr_psoc *psoc,
			      const void *data, int data_len,
			      bool is_ndp_allowed,
			      struct wireless_dev *wdev);

/**
 * os_if_nan_register_hdd_callbacks: os_if api to register hdd callbacks
 * @psoc: pointer to psoc object
 * @cb_obj: struct pointer containing callbacks
 *
 * Return: status of operation
 */
int os_if_nan_register_hdd_callbacks(struct wlan_objmgr_psoc *psoc,
				     struct nan_callbacks *cb_obj);

/**
 * os_if_nan_register_lim_callbacks: os_if api to register lim callbacks
 * @psoc: pointer to psoc object
 * @cb_obj: struct pointer containing callbacks
 *
 * Return: status of operation
 */
int os_if_nan_register_lim_callbacks(struct wlan_objmgr_psoc *psoc,
				     struct nan_callbacks *cb_obj);

/**
 * os_if_nan_post_ndi_create_rsp: os_if api to pos ndi create rsp to umac nan
 * component
 * @psoc: pointer to psoc object
 * @vdev_id: vdev id of ndi
 * @success: if create was success or failure
 *
 * Return: None
 */
void os_if_nan_post_ndi_create_rsp(struct wlan_objmgr_psoc *psoc,
				   uint8_t vdev_id, bool success);

/**
 * os_if_nan_post_ndi_delete_rsp: os_if api to pos ndi delete rsp to umac nan
 * component
 * @psoc: pointer to psoc object
 * @vdev_id: vdev id of ndi
 * @success: if delete was success or failure
 *
 * Return: None
 */
void os_if_nan_post_ndi_delete_rsp(struct wlan_objmgr_psoc *psoc,
				   uint8_t vdev_id, bool success);

/**
 * os_if_nan_ndi_session_end: os_if api to process ndi session end
 * component
 * @vdev: pointer to vdev deleted
 *
 * Return: None
 */
void os_if_nan_ndi_session_end(struct wlan_objmgr_vdev *vdev);

/**
 * os_if_nan_set_ndi_state: os_if api set NDI state
 * @vdev: pointer to vdev deleted
 * @state: value to set
 *
 * Return: status of operation
 */
static inline QDF_STATUS os_if_nan_set_ndi_state(struct wlan_objmgr_vdev *vdev,
						 uint32_t state)
{
	return ucfg_nan_set_ndi_state(vdev, state);
}

/**
 * os_if_nan_set_ndp_create_transaction_id: set ndp create transaction id
 * @vdev: pointer to vdev object
 * @val: value to set
 *
 * Return: status of operation
 */
static inline QDF_STATUS os_if_nan_set_ndp_create_transaction_id(
						struct wlan_objmgr_vdev *vdev,
						uint16_t val)
{
	return ucfg_nan_set_ndp_create_transaction_id(vdev, val);
}

/**
 * os_if_nan_set_ndp_delete_transaction_id: set ndp delete transaction id
 * @vdev: pointer to vdev object
 * @val: value to set
 *
 * Return: status of operation
 */
static inline QDF_STATUS os_if_nan_set_ndp_delete_transaction_id(
						struct wlan_objmgr_vdev *vdev,
						uint16_t val)
{
	return ucfg_nan_set_ndp_delete_transaction_id(vdev, val);
}

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
/**
 * os_if_nan_stop() - Stop NAN discovery
 * @psoc: Pointer to psoc object
 * @vdev_id: NAN vdev id
 *
 * This function stops NAN discovery on the specified vdev.
 *
 * Return: 0 on success, negative error code on failure
 */
int os_if_nan_stop(struct wlan_objmgr_psoc *psoc, uint8_t vdev_id);

/**
 * os_if_nan_start() - start nan
 * @psoc: Pointer to psoc
 * @pdev: pointer to pdev object
 * @vdev_id: NAN vdev id
 * @conf: nan configuration
 *
 * Return: 0 on success, negative error code on failure
 */
int os_if_nan_start(struct wlan_objmgr_psoc *psoc,
		    struct wlan_objmgr_pdev *pdev, uint8_t vdev_id,
		    struct cfg80211_nan_conf *conf);

/**
 * os_if_nan_change_conf() - nan change config
 * @psoc: psoc object
 * @pdev: pointer to pdev object
 * @vdev_id: NAN vdev id
 * @conf: nan config
 * @changes: nan config changes
 *
 * Return: 0 on success, negative error code on failure
 */
int os_if_nan_change_conf(struct wlan_objmgr_psoc *psoc,
			  struct wlan_objmgr_pdev *pdev, uint8_t vdev_id,
			  struct cfg80211_nan_conf *conf,
			  u32 changes);

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 18, 0))
/**
 * os_if_nan_process_local_schedule() - Process NAN local schedule request
 * @vdev_id: vdev ID
 * @psoc: pointer to psoc object
 * @sched: pointer to cfg80211 NAN local schedule structure
 *
 * This function processes the NAN local schedule configuration from cfg80211,
 * converts it to internal format, validates it, and sends it to firmware.
 *
 * Return: 0 on success, negative errno on failure
 */
int os_if_nan_process_local_schedule(uint8_t vdev_id,
				     struct wlan_objmgr_psoc *psoc,
				     struct cfg80211_nan_local_sched *sched);

/**
 * os_if_nan_process_peer_schedule() - Process NAN peer schedule request
 * @vdev_id: vdev ID
 * @psoc: pointer to psoc object
 * @sched: pointer to os_if NAN peer schedule structure
 *
 * This function processes the NAN peer schedule configuration from os_if,
 * converts it to internal format, validates it, and sends it to firmware.
 *
 * Return: 0 on success, negative errno on failure
 */
int os_if_nan_process_peer_schedule(uint8_t vdev_id,
				    struct wlan_objmgr_psoc *psoc,
				    struct cfg80211_nan_peer_sched *sched);
#endif /* (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 18, 0)) */

/**
 * os_if_nan_process_peer_params() - Process NAN peer parameters
 * @vdev_id: vdev ID
 * @psoc: pointer to psoc object
 * @params: pointer to peer parameters
 * @mac_addr: peer MAC address
 *
 * This function processes NAN peer parameters configuration request
 * from cfg80211 and sends it to firmware through lower layers.
 *
 * Return: 0 on success, negative error code on failure
 */
int os_if_nan_process_peer_params(uint8_t vdev_id,
				  struct wlan_objmgr_psoc *psoc,
				  struct station_parameters *params,
				  struct qdf_mac_addr *mac_addr);

/**
 * os_if_nan_ndi_peer_create() - Create NDI peer
 * @vdev_id: vdev ID
 * @psoc: pointer to psoc object
 * @peer_mac: peer MAC address
 *
 * This function creates an NDI peer by calling the UCFG layer which
 * invokes the existing lim_add_ndi_peer_converged callback.
 *
 * Return: 0 on success, negative error code on failure
 */
int os_if_nan_ndi_peer_create(uint8_t vdev_id,
			      struct wlan_objmgr_psoc *psoc,
			      struct qdf_mac_addr *peer_mac);

/**
 * os_if_nan_process_del_sta() - Process station deletion request
 * @vdev_id: VDEV ID for the NAN interface
 * @psoc: Pointer to psoc object
 * @peer_addr: MAC address of peer to delete
 *
 * This function processes a station deletion request from cfg80211/netlink
 * and forwards it to the NAN core layer.
 *
 * Return: 0 on success, negative error code on failure
 */
int os_if_nan_process_del_sta(uint8_t vdev_id,
			      struct wlan_objmgr_psoc *psoc,
			      const uint8_t *peer_addr);
#endif /* WLAN_FEATURE_NAN && FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE */

/**
 * os_if_process_nan_req: os_if api to handle NAN requests attached to the
 * vendor command QCA_NL80211_VENDOR_SUBCMD_NAN_EXT
 * @pdev: pointer to pdev object
 * @vdev_id: NAN vdev id
 * @data: request data. contains vendor cmd tlvs
 * @data_len: length of data
 *
 * Return: status of operation
 */
int os_if_process_nan_req(struct wlan_objmgr_pdev *pdev, uint8_t vdev_id,
			  const void *data, int data_len);

#if defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE)
/**
 * os_if_nan_add_func() - OS IF API to add a NAN discovery service function
 * @psoc: Pointer to PSOC object
 * @vdev_id: VDEV ID of the NAN discovery interface
 * @nan_func: Pointer to NAN function parameters from cfg80211
 *
 * Return: 0 on success, negative error code on failure
 */
int os_if_nan_add_func(struct wlan_objmgr_psoc *psoc, uint8_t vdev_id,
		       struct cfg80211_nan_func *nan_func);

/**
 * os_if_nan_del_func() - OS IF API to delete a NAN discovery function
 * @psoc: Pointer to PSOC object
 * @vdev_id: VDEV ID of the NAN discovery interface
 * @cookie: kernel cookie identifying the function to delete
 *
 * Return: 0 on success, negative error code on failure
 */
int os_if_nan_del_func(struct wlan_objmgr_psoc *psoc, uint8_t vdev_id,
		       u64 cookie);
#else
static inline
int os_if_nan_add_func(struct wlan_objmgr_psoc *psoc, uint8_t vdev_id,
		       struct cfg80211_nan_func *nan_func)
{
	return -EOPNOTSUPP;
}

static inline
int os_if_nan_del_func(struct wlan_objmgr_psoc *psoc, uint8_t vdev_id,
		       u64 cookie)
{
	return -EOPNOTSUPP;
}
#endif /* FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE */
#else

static inline void os_if_nan_post_ndi_create_rsp(struct wlan_objmgr_psoc *psoc,
						 uint8_t vdev_id, bool success)
{
}

static inline void os_if_nan_post_ndi_delete_rsp(struct wlan_objmgr_psoc *psoc,
						 uint8_t vdev_id, bool success)
{
}

#endif /* WLAN_FEATURE_NAN */

#if defined(WLAN_FEATURE_NAN) && defined(WLAN_CHIPSET_STATS)
/**
 * os_if_cstats_log_ndp_initiator_req_evt() - Chipset stats for ndp
 * initiator request
 *
 * @req : pointer to nan_datapath_initiator_req
 *
 * Return : void
 */
void
os_if_cstats_log_ndp_initiator_req_evt(struct nan_datapath_initiator_req *req);

/**
 * os_if_cstats_log_ndp_responder_req_evt() - Chipset stats for ndp
 * responder request
 *
 * @vdev : pointer to vdev object
 * @req : pointer to nan_datapath_responder_req
 *
 * Return : void
 */
void
os_if_cstats_log_ndp_responder_req_evt(struct wlan_objmgr_vdev *vdev,
				       struct nan_datapath_responder_req *req);

/**
 * os_if_cstats_log_ndp_end_req_evt() - Chipset stats for ndp end
 * request event
 *
 * @vdev : pointer to vdev object
 * @rq : pointer to nan_datapath_end_req
 *
 * Return : void
 */
void os_if_cstats_log_ndp_end_req_evt(struct wlan_objmgr_vdev *vdev,
				      struct nan_datapath_end_req *rq);

/**
 * os_if_cstats_log_ndp_initiator_resp_evt() - Chipset stats for ndp
 * initiator request event
 *
 * @vdev : pointer to vdev object
 * @rsp : pointer to nan_datapath_end_req
 *
 * Return : void
 */
void
os_if_cstats_log_ndp_initiator_resp_evt(struct wlan_objmgr_vdev *vdev,
					struct nan_datapath_initiator_rsp *rsp);

/**
 * os_if_cstats_log_ndp_responder_resp_evt() - Chipset stats for ndp
 * responder response event
 *
 * @vdev : pointer to vdev object
 * @rsp : pointer to nan_datapath_responder_rsp
 *
 * Return : void
 */
void
os_if_cstats_log_ndp_responder_resp_evt(struct wlan_objmgr_vdev *vdev,
					struct nan_datapath_responder_rsp *rsp);

/**
 * os_if_cstats_log_ndp_indication_evt() - Chipset stats for ndp
 * indication event
 *
 * @vdev : pointer to vdev object
 * @evt : pointer to nan_datapath_indication_event object
 *
 * Return : void
 */
void
os_if_cstats_log_ndp_indication_evt(struct wlan_objmgr_vdev *vdev,
				    struct nan_datapath_indication_event *evt);

/**
 * os_if_cstats_log_ndp_confirm_evt() - Chipset stats for ndp
 * confirm event
 *
 * @vdev : pointer to vdev object
 * @nc : pointer to nan_datapath_confirm_event
 *
 * Return : void
 */
void os_if_cstats_log_ndp_confirm_evt(struct wlan_objmgr_vdev *vdev,
				      struct nan_datapath_confirm_event *nc);

/**
 * os_if_cstats_log_ndp_end_rsp_evt() - Chipset stats for ndp
 * end response event
 *
 * @vdev : pointer to vdev object
 * @rsp : pointer to nan_datapath_end_rsp_event object
 *
 * Return : void
 */
void os_if_cstats_log_ndp_end_rsp_evt(struct wlan_objmgr_vdev *vdev,
				      struct nan_datapath_end_rsp_event *rsp);

/**
 * os_if_cstats_log_ndp_new_peer_evt() - Chipset stats for ndp
 * new peer event
 *
 * @vdev : pointer to vdev object
 * @peer_ind : pointer to nan_datapath_peer_ind object
 *
 * Return : void
 */
void os_if_cstats_log_ndp_new_peer_evt(struct wlan_objmgr_vdev *vdev,
				       struct nan_datapath_peer_ind *peer_ind);

/**
 * os_if_cstats_log_ndi_delete_resp_evt() - Chipset stats for ndi
 * delete response event
 *
 * @vdev : pointer to vdev object
 * @rsp : pointer to nan_datapath_inf_delete_rsp object
 *
 * Return : void
 */
void
os_if_cstats_log_ndi_delete_resp_evt(struct wlan_objmgr_vdev *vdev,
				     struct nan_datapath_inf_delete_rsp *rsp);

/**
 * os_if_cstats_log_nan_disc_enable_req_evt() - Chipset stats for nan
 * discovery enable request
 *
 * @vdev_id : pointer to vdev object
 * @nan_req : pointer to nan_enable_req object
 *
 * Return : void
 */
void os_if_cstats_log_nan_disc_enable_req_evt(uint8_t vdev_id,
					      struct nan_enable_req *nan_req);

/**
 * os_if_cstats_log_disable_nan_disc_evt() - Chipset stats for nan
 * discovery disable event
 *
 * @pdev : pointer to pdev object
 * @vdev_id : vdev ID
 *
 * Return : void
 */
void os_if_cstats_log_disable_nan_disc_evt(struct wlan_objmgr_pdev *pdev,
					   uint8_t vdev_id);
#else
static inline void
os_if_cstats_log_ndp_initiator_req_evt(struct nan_datapath_initiator_req *req)
{
}

static inline void
os_if_cstats_log_ndp_responder_req_evt(struct wlan_objmgr_vdev *vdev,
				       struct nan_datapath_responder_req *req)
{
}

static inline void
os_if_cstats_log_ndp_end_req_evt(struct wlan_objmgr_vdev *vdev,
				 struct nan_datapath_end_req *rq)
{
}

static inline void
os_if_cstats_log_ndp_initiator_resp_evt(struct wlan_objmgr_vdev *vdev,
					struct nan_datapath_initiator_rsp *rsp)
{
}

static inline void
os_if_cstats_log_ndp_responder_resp_evt(struct wlan_objmgr_vdev *vdev,
					struct nan_datapath_responder_rsp *rsp)
{
}

static inline void
os_if_cstats_log_ndp_indication_evt(struct wlan_objmgr_vdev *vdev,
				    struct nan_datapath_indication_event *event)
{
}

static inline void
os_if_cstats_log_ndp_confirm_evt(struct wlan_objmgr_vdev *vdev,
				 struct nan_datapath_confirm_event *nc)
{
}

static inline void
os_if_cstats_log_ndp_end_rsp_evt(struct wlan_objmgr_vdev *vdev,
				 struct nan_datapath_end_rsp_event *rsp)
{
}

static inline void
os_if_cstats_log_ndp_new_peer_evt(struct wlan_objmgr_vdev *vdev,
				  struct nan_datapath_peer_ind *peer_ind)
{
}

static inline void
os_if_cstats_log_ndi_delete_resp_evt(struct wlan_objmgr_vdev *vdev,
				     struct nan_datapath_inf_delete_rsp *rsp)
{
}

static inline void
os_if_cstats_log_nan_disc_enable_req_evt(uint8_t vdev_id,
					 struct nan_enable_req *nan_req)
{
}

static inline void
os_if_cstats_log_disable_nan_disc_evt(struct wlan_objmgr_pdev *pdev,
				      uint8_t vdev_id)
{
}
#endif /* WLAN_CHIPSET_STATS */

#if defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE) && defined(WLAN_FEATURE_NAN)
struct nan_followup_attrs;
struct cfg80211_nan_match_params;

/**
 * os_if_nan_followup_fill_match_params() - Fill cfg80211_nan_match_params
 *     from a parsed NAN Follow-up indication
 * @attrs:    Parsed follow-up attributes
 * @match:    Kernel match params struct to populate
 * @csid_buf: Single-element u32 buffer for cipher_suites (caller-owned)
 */
void os_if_nan_followup_fill_match_params(
		const struct nan_followup_attrs *attrs,
		struct cfg80211_nan_match_params *match,
		u32 *csid_buf);
#endif /* FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE && WLAN_FEATURE_NAN */
#endif
