/*
 * Copyright (c) 2016-2021 The Linux Foundation. All rights reserved.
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
 * DOC: contains nan target if functions
 */

#include "../../../nan/core/src/nan_main_i.h"
#include "nan_public_structs.h"
#include "nan_ucfg_api.h"
#include "target_if_nan.h"
#include "wlan_nan_api.h"
#include "wmi_unified_nan_api.h"
#include "target_if.h"
#include "wmi_unified_api.h"
#include "scheduler_api.h"
#include <wmi_unified.h>

static QDF_STATUS target_if_nan_event_flush_cb(struct scheduler_msg *msg)
{
	struct wlan_objmgr_psoc *psoc;

	if (!msg || !msg->bodyptr) {
		target_if_err("Empty message for NAN Discovery event");
		return QDF_STATUS_E_INVAL;
	}

	psoc = ((struct nan_event_params *)msg->bodyptr)->psoc;
	wlan_objmgr_psoc_release_ref(psoc, WLAN_NAN_ID);
	qdf_mem_free(msg->bodyptr);
	msg->bodyptr = NULL;

	return QDF_STATUS_SUCCESS;
}

static QDF_STATUS target_if_nan_event_dispatcher(struct scheduler_msg *msg)
{
	struct wlan_nan_rx_ops *nan_rx_ops;
	struct nan_event_params *nan_rsp;
	struct wlan_objmgr_psoc *psoc;
	QDF_STATUS status;

	nan_rsp = msg->bodyptr;
	psoc = nan_rsp->psoc;

	nan_rx_ops = nan_psoc_get_rx_ops(psoc);
	if (!nan_rx_ops) {
		target_if_err("nan_rx_ops is null");
		status = QDF_STATUS_E_NULL_VALUE;
	} else {
		status = nan_rx_ops->nan_discovery_event_rx(msg);
	}

	target_if_nan_event_flush_cb(msg);
	return status;
}

static QDF_STATUS target_if_ndp_event_flush_cb(struct scheduler_msg *msg)
{
	void *ptr = msg->bodyptr;
	struct wlan_objmgr_vdev *vdev = NULL;

	switch (msg->type) {
	case NDP_INITIATOR_RSP:
		vdev = ((struct nan_datapath_initiator_rsp *)ptr)->vdev;
		break;
	case NDP_INDICATION:
		vdev = ((struct nan_datapath_indication_event *)ptr)->vdev;
		break;
	case NDP_CONFIRM:
		vdev = ((struct nan_datapath_confirm_event *)ptr)->vdev;
		break;
	case NDP_RESPONDER_RSP:
		vdev = ((struct nan_datapath_responder_rsp *)ptr)->vdev;
		break;
	case NDP_END_RSP:
		vdev = ((struct nan_datapath_end_rsp_event *)ptr)->vdev;
		break;
	case NDP_END_IND:
		vdev = ((struct nan_datapath_end_indication_event *)ptr)->vdev;
		break;
	case NDP_SCHEDULE_UPDATE:
		vdev = ((struct nan_datapath_sch_update_event *)ptr)->vdev;
		break;
	case NDP_HOST_UPDATE:
		vdev = ((struct nan_datapath_host_event *)ptr)->vdev;
		break;
	case NAN_LOCAL_SCHEDULE_RSP:
		/* vdev_id in response; retrieved in dispatcher */
		break;
	case NAN_PEER_SCHEDULE_RSP:
		/* vdev_id in response, retrieved in dispatcher */
		break;
	case NAN_PEER_PARAMS_RSP:
		/* vdev_id in response, retrieved in dispatcher */
		break;
	case NDP_CHANNEL_INFO:
		vdev = ((struct nan_ndp_channel_info_event *)ptr)->vdev;
		break;
	default:
		break;
	}

	if (vdev)
		wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);
	qdf_mem_free(msg->bodyptr);
	msg->bodyptr = NULL;

	return QDF_STATUS_SUCCESS;
}

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
static QDF_STATUS target_if_nan_local_schedule_event_dispatcher(
					struct scheduler_msg *msg)
{
	QDF_STATUS status;
	struct wlan_nan_rx_ops *nan_rx_ops;
	struct nan_local_sched_rsp *rsp = msg->bodyptr;
	struct wlan_objmgr_psoc *psoc = rsp->psoc;

	if (!psoc) {
		target_if_err("psoc is null");
		status = QDF_STATUS_E_NULL_VALUE;
		goto free_res;
	}

	nan_rx_ops = nan_psoc_get_rx_ops(psoc);
	if (!nan_rx_ops) {
		target_if_err("nan_rx_ops is null");
		status = QDF_STATUS_E_NULL_VALUE;
		goto free_res;
	}

	status = nan_rx_ops->nan_datapath_event_rx(msg);

free_res:
	qdf_mem_free(msg->bodyptr);
	msg->bodyptr = NULL;
	return status;
}

static QDF_STATUS target_if_nan_peer_schedule_event_dispatcher(
					struct scheduler_msg *msg)
{
	QDF_STATUS status;
	struct wlan_nan_rx_ops *nan_rx_ops;
	struct nan_peer_sched_rsp *rsp = msg->bodyptr;
	struct wlan_objmgr_psoc *psoc = rsp->psoc;

	if (!psoc) {
		target_if_err("psoc is null");
		status = QDF_STATUS_E_NULL_VALUE;
		goto free_res;
	}

	nan_rx_ops = nan_psoc_get_rx_ops(psoc);
	if (!nan_rx_ops) {
		target_if_err("nan_rx_ops is null");
		status = QDF_STATUS_E_NULL_VALUE;
		goto free_res;
	}

	status = nan_rx_ops->nan_datapath_event_rx(msg);

free_res:
	qdf_mem_free(msg->bodyptr);
	msg->bodyptr = NULL;
	return status;
}

static QDF_STATUS target_if_nan_peer_params_event_dispatcher(
					struct scheduler_msg *msg)
{
	QDF_STATUS status;
	struct wlan_nan_rx_ops *nan_rx_ops;
	struct nan_peer_params_rsp *rsp = msg->bodyptr;
	struct wlan_objmgr_psoc *psoc = rsp->psoc;

	if (!psoc) {
		target_if_err("psoc is null");
		status = QDF_STATUS_E_NULL_VALUE;
		goto free_res;
	}

	nan_rx_ops = nan_psoc_get_rx_ops(psoc);
	if (!nan_rx_ops) {
		target_if_err("nan_rx_ops is null");
		status = QDF_STATUS_E_NULL_VALUE;
		goto free_res;
	}

	status = nan_rx_ops->nan_datapath_event_rx(msg);

free_res:
	qdf_mem_free(msg->bodyptr);
	msg->bodyptr = NULL;
	return status;
}
#else
static inline QDF_STATUS target_if_nan_local_schedule_event_dispatcher(
					struct scheduler_msg *msg)
{
	qdf_mem_free(msg->bodyptr);
	msg->bodyptr = NULL;
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS target_if_nan_peer_schedule_event_dispatcher(
					struct scheduler_msg *msg)
{
	qdf_mem_free(msg->bodyptr);
	msg->bodyptr = NULL;
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS target_if_nan_peer_params_event_dispatcher(
					struct scheduler_msg *msg)
{
	qdf_mem_free(msg->bodyptr);
	msg->bodyptr = NULL;
	return QDF_STATUS_E_NOSUPPORT;
}
#endif /* WLAN_FEATURE_NAN && FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE */

static QDF_STATUS target_if_ndp_event_dispatcher(struct scheduler_msg *msg)
{
	QDF_STATUS status;
	void *ptr = msg->bodyptr;
	struct wlan_objmgr_psoc *psoc;
	struct wlan_objmgr_vdev *vdev = NULL;
	struct wlan_nan_rx_ops *nan_rx_ops;

	switch (msg->type) {
	case NDP_INITIATOR_RSP:
		vdev = ((struct nan_datapath_initiator_rsp *)ptr)->vdev;
		break;
	case NDP_INDICATION:
		vdev = ((struct nan_datapath_indication_event *)ptr)->vdev;
		break;
	case NDP_CONFIRM:
		vdev = ((struct nan_datapath_confirm_event *)ptr)->vdev;
		break;
	case NDP_RESPONDER_RSP:
		vdev = ((struct nan_datapath_responder_rsp *)ptr)->vdev;
		break;
	case NDP_END_RSP:
		vdev = ((struct nan_datapath_end_rsp_event *)ptr)->vdev;
		break;
	case NDP_END_IND:
		vdev = ((struct nan_datapath_end_indication_event *)ptr)->vdev;
		break;
	case NDP_SCHEDULE_UPDATE:
		vdev = ((struct nan_datapath_sch_update_event *)ptr)->vdev;
		break;
	case NDP_HOST_UPDATE:
		vdev = ((struct nan_datapath_host_event *)ptr)->vdev;
		break;
	case NAN_LOCAL_SCHEDULE_RSP:
		/* Use dedicated dispatcher for local schedule response */
		return target_if_nan_local_schedule_event_dispatcher(msg);
	case NAN_PEER_SCHEDULE_RSP:
		/* Use dedicated dispatcher for peer schedule response */
		return target_if_nan_peer_schedule_event_dispatcher(msg);
	case NAN_PEER_PARAMS_RSP:
		/* Use dedicated dispatcher for peer params response */
		return target_if_nan_peer_params_event_dispatcher(msg);
	case NDP_CHANNEL_INFO:
		vdev = ((struct nan_ndp_channel_info_event *)ptr)->vdev;
		break;
	default:
		target_if_err("invalid msg type %d", msg->type);
		status = QDF_STATUS_E_INVAL;
		goto free_res;
	}

	if (!vdev) {
		target_if_err("vdev is null");
		status = QDF_STATUS_E_NULL_VALUE;
		goto free_res;
	}

	psoc = wlan_vdev_get_psoc(vdev);
	if (!psoc) {
		target_if_err("psoc is null");
		status = QDF_STATUS_E_NULL_VALUE;
		goto free_res;
	}

	nan_rx_ops = nan_psoc_get_rx_ops(psoc);
	if (!nan_rx_ops) {
		target_if_err("nan_rx_ops is null");
		status = QDF_STATUS_E_NULL_VALUE;
		goto free_res;
	}

	status = nan_rx_ops->nan_datapath_event_rx(msg);
free_res:
	if (vdev)
		wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);
	qdf_mem_free(msg->bodyptr);
	msg->bodyptr = NULL;
	return status;
}

static QDF_STATUS target_if_nan_ndp_initiator_req(
			struct nan_datapath_initiator_req *ndp_req)
{
	QDF_STATUS status;
	struct wmi_unified *wmi_handle;
	struct wlan_objmgr_psoc *psoc;
	struct scheduler_msg pe_msg = {0};
	struct wlan_nan_rx_ops *nan_rx_ops;
	struct nan_datapath_initiator_rsp ndp_rsp = {0};

	if (!ndp_req) {
		target_if_err("ndp_req is null.");
		return QDF_STATUS_E_INVAL;
	}

	psoc = wlan_vdev_get_psoc(ndp_req->vdev);
	if (!psoc) {
		target_if_err("psoc is null.");
		return QDF_STATUS_E_INVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null.");
		return QDF_STATUS_E_INVAL;
	}

	nan_rx_ops = nan_psoc_get_rx_ops(psoc);
	if (!nan_rx_ops) {
		target_if_err("nan_rx_ops is null.");
		return QDF_STATUS_E_INVAL;
	}

	status = wmi_unified_ndp_initiator_req_cmd_send(wmi_handle, ndp_req);
	if (QDF_IS_STATUS_SUCCESS(status))
		return status;

	ndp_rsp.vdev = ndp_req->vdev;
	ndp_rsp.transaction_id = ndp_req->transaction_id;
	ndp_rsp.ndp_instance_id = ndp_req->service_instance_id;
	ndp_rsp.status = NAN_DATAPATH_DATA_INITIATOR_REQ_FAILED;
	pe_msg.type = NDP_INITIATOR_RSP;
	pe_msg.bodyptr = &ndp_rsp;
	if (nan_rx_ops->nan_datapath_event_rx)
		nan_rx_ops->nan_datapath_event_rx(&pe_msg);

	return status;
}

static int target_if_nan_dmesg_handler(ol_scn_t scn, uint8_t *data,
				       uint32_t data_len)
{
	QDF_STATUS status;
	struct nan_dump_msg msg;
	struct wmi_unified *wmi_handle;
	struct wlan_objmgr_psoc *psoc;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return -EINVAL;
	}

	status = wmi_extract_nan_msg(wmi_handle, data, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		return -EINVAL;
	}

	if (!msg.msg) {
		target_if_err("msg not present %d", msg.data_len);
		return -EINVAL;
	}

	target_if_info("%s", msg.msg);

	return 0;
}

#if defined(WLAN_FEATURE_NAN) && \
	(defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE) || \
	 defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE))
/**
 * target_if_nan_disable_rsp_handler() - Handler for NAN disable response event
 * @scn: scn handle
 * @data: Event data buffer from firmware
 * @len: Length of event data
 *
 * This function handles the WMI_NAN_DISABLE_RSP_EVENTID event from firmware.
 * It extracts the NAN disable response parameters, allocates memory for the
 * event structure, obtains a PSOC reference, and posts the event to the
 * scheduler for processing by the NAN discovery event dispatcher.
 *
 * Return: 0 on success, negative error code on failure
 */
static int target_if_nan_disable_rsp_handler(ol_scn_t scn, uint8_t *data,
					     uint32_t len)
{
	struct nan_event_params *nan_rsp, temp_evt_params = {0};
	struct scheduler_msg msg = {0};
	struct wmi_unified *wmi_handle;
	struct wlan_objmgr_psoc *psoc;
	QDF_STATUS status;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return -EINVAL;
	}

	status = wmi_extract_nan_disable_rsp_event(wmi_handle, data,
						   &temp_evt_params);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		return -EINVAL;
	}

	nan_rsp = qdf_mem_malloc(sizeof(*nan_rsp) + temp_evt_params.buf_len);
	if (!nan_rsp)
		return -ENOMEM;

	qdf_mem_copy(nan_rsp, &temp_evt_params, sizeof(*nan_rsp));
	if (temp_evt_params.buf_len)
		qdf_mem_copy(nan_rsp->buf, temp_evt_params.buf,
			     temp_evt_params.buf_len);

	status = wlan_objmgr_psoc_try_get_ref(psoc, WLAN_NAN_ID);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("Failed to obtain psoc ref");
		qdf_mem_free(nan_rsp);
		return -EACCES;
	}

	nan_rsp->psoc = psoc;

	msg.bodyptr = nan_rsp;
	msg.type = nan_rsp->evt_type;
	msg.callback = target_if_nan_event_dispatcher;
	msg.flush_callback = target_if_nan_event_flush_cb;
	target_if_debug("NAN Event sent: %d", msg.type);
	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("failed to post msg, status: %d", status);
		target_if_nan_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}

/**
 * target_if_nan_disable_ind_handler() - Handler for NAN disable indication event
 * @scn: scn handle
 * @data: Event data buffer from firmware
 * @len: Length of event data
 *
 * This function handles the WMI_NAN_DISABLE_IND_EVENTID event from firmware.
 * It extracts the NAN disable indication parameters, allocates memory for the
 * event structure, obtains a PSOC reference, and posts the event to the
 * scheduler for processing by the NAN discovery event dispatcher. This
 * indication is sent by firmware when NAN is disabled autonomously.
 *
 * Return: 0 on success, negative error code on failure
 */
static int target_if_nan_disable_ind_handler(ol_scn_t scn, uint8_t *data,
					     uint32_t len)
{
	struct nan_event_params *nan_rsp, temp_evt_params = {0};
	struct scheduler_msg msg = {0};
	struct wmi_unified *wmi_handle;
	struct wlan_objmgr_psoc *psoc;
	QDF_STATUS status;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return -EINVAL;
	}

	status = wmi_extract_nan_disable_ind_event(wmi_handle, data,
						   &temp_evt_params);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		return -EINVAL;
	}

	nan_rsp = qdf_mem_malloc(sizeof(*nan_rsp) + temp_evt_params.buf_len);
	if (!nan_rsp)
		return -ENOMEM;

	qdf_mem_copy(nan_rsp, &temp_evt_params, sizeof(*nan_rsp));
	if (temp_evt_params.buf_len)
		qdf_mem_copy(nan_rsp->buf, temp_evt_params.buf,
			     temp_evt_params.buf_len);

	status = wlan_objmgr_psoc_try_get_ref(psoc, WLAN_NAN_ID);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("Failed to obtain psoc ref");
		qdf_mem_free(nan_rsp);
		return -EACCES;
	}
	nan_rsp->psoc = psoc;

	msg.bodyptr = nan_rsp;
	msg.type = nan_rsp->evt_type;
	msg.callback = target_if_nan_event_dispatcher;
	msg.flush_callback = target_if_nan_event_flush_cb;
	target_if_debug("NAN Event sent: %d", msg.type);
	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("failed to post msg, status: %d", status);
		target_if_nan_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}

static int target_if_nan_enable_rsp_handler(ol_scn_t scn, uint8_t *data,
					    uint32_t len)
{
	struct nan_event_params *nan_rsp;
	struct nan_enable_rsp_params fw_evt_params = {0};
	struct scheduler_msg msg = {0};
	struct wmi_unified *wmi_handle;
	struct wlan_objmgr_psoc *psoc;
	QDF_STATUS status;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return -EINVAL;
	}

	status = wmi_extract_nan_enable_rsp_event(wmi_handle, data,
						  &fw_evt_params);

	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		return -EINVAL;
	}
	nan_rsp = qdf_mem_malloc(sizeof(*nan_rsp));
	if (!nan_rsp)
		return -ENOMEM;

	status = wlan_objmgr_psoc_try_get_ref(psoc, WLAN_NAN_ID);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("Failed to obtain psoc ref");
		qdf_mem_free(nan_rsp);
		return -EACCES;
	}
	nan_rsp->evt_type = nan_event_id_enable_rsp;
	nan_rsp->is_nan_enable_success = (fw_evt_params.status == 0);
	nan_rsp->vdev_id = fw_evt_params.vdev_id;
	nan_rsp->mac_id = fw_evt_params.mac_id;
	nan_rsp->psoc = psoc;
	msg.bodyptr = nan_rsp;
	msg.type = nan_rsp->evt_type;
	msg.callback = target_if_nan_event_dispatcher;
	msg.flush_callback = target_if_nan_event_flush_cb;
	target_if_debug("NAN Event sent: %d", msg.type);
	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("failed to post msg, status: %d", status);
		target_if_nan_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}
#endif /* WLAN_FEATURE_NAN && (STANDARD_MODE || OFFLOAD_MODE) */
static int target_if_ndp_initiator_rsp_handler(ol_scn_t scn, uint8_t *data,
						uint32_t len)
{
	QDF_STATUS status;
	struct wmi_unified *wmi_handle;
	struct wlan_objmgr_psoc *psoc;
	struct scheduler_msg msg = {0};
	struct nan_datapath_initiator_rsp *rsp;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return -EINVAL;
	}

	rsp = qdf_mem_malloc(sizeof(*rsp));
	if (!rsp)
		return -ENOMEM;

	status = wmi_extract_ndp_initiator_rsp(wmi_handle, data, rsp);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		qdf_mem_free(rsp);
		return -EINVAL;
	}

	msg.bodyptr = rsp;
	msg.type = NDP_INITIATOR_RSP;
	msg.callback = target_if_ndp_event_dispatcher;
	msg.flush_callback = target_if_ndp_event_flush_cb;
	target_if_debug("NDP_INITIATOR_RSP sent: %d", msg.type);
	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_ndp_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}

static int target_if_ndp_ind_handler(ol_scn_t scn, uint8_t *data,
				     uint32_t data_len)
{
	QDF_STATUS status;
	struct wlan_objmgr_psoc *psoc;
	struct wmi_unified *wmi_handle;
	struct scheduler_msg msg = {0};
	struct nan_datapath_indication_event *rsp;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return -EINVAL;
	}

	rsp = qdf_mem_malloc(sizeof(*rsp));
	if (!rsp)
		return -ENOMEM;

	status = wmi_extract_ndp_ind(wmi_handle, data, rsp);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		qdf_mem_free(rsp);
		return -EINVAL;
	}

	msg.bodyptr = rsp;
	msg.type = NDP_INDICATION;
	msg.callback = target_if_ndp_event_dispatcher;
	msg.flush_callback = target_if_ndp_event_flush_cb;
	target_if_debug("NDP_INDICATION sent: %d", msg.type);
	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_ndp_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}

static int target_if_ndp_confirm_handler(ol_scn_t scn, uint8_t *data,
					uint32_t data_len)
{
	QDF_STATUS status;
	struct wlan_objmgr_psoc *psoc;
	struct wmi_unified *wmi_handle;
	struct scheduler_msg msg = {0};
	struct nan_datapath_confirm_event *rsp;
	uint8_t i;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return -EINVAL;
	}

	rsp = qdf_mem_malloc(sizeof(*rsp));
	if (!rsp)
		return -ENOMEM;

	status = wmi_extract_ndp_confirm(wmi_handle, data, rsp);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		qdf_mem_free(rsp);
		return -EINVAL;
	}

	for (i = 0; i < rsp->num_channels; i++)
		rsp->ch[i].ch_width =
		  target_if_wmi_chan_width_to_phy_ch_width(rsp->ch[i].ch_width);

	msg.bodyptr = rsp;
	msg.type = NDP_CONFIRM;
	msg.callback = target_if_ndp_event_dispatcher;
	msg.flush_callback = target_if_ndp_event_flush_cb;
	target_if_debug("NDP_CONFIRM sent: %d", msg.type);
	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_ndp_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}

static QDF_STATUS target_if_nan_ndp_responder_req(
				struct nan_datapath_responder_req *req)
{
	QDF_STATUS status;
	struct wmi_unified *wmi_handle;
	struct wlan_objmgr_psoc *psoc;
	struct scheduler_msg pe_msg = {0};
	struct wlan_nan_rx_ops *nan_rx_ops;
	struct nan_datapath_responder_rsp rsp = {0};

	if (!req) {
		target_if_err("Invalid req.");
		return QDF_STATUS_E_INVAL;
	}

	psoc = wlan_vdev_get_psoc(req->vdev);
	if (!psoc) {
		target_if_err("psoc is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	nan_rx_ops = nan_psoc_get_rx_ops(psoc);
	if (!nan_rx_ops) {
		target_if_err("nan_rx_ops is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	status = wmi_unified_ndp_responder_req_cmd_send(wmi_handle, req);
	if (QDF_IS_STATUS_SUCCESS(status))
		return status;

	rsp.vdev = req->vdev;
	rsp.transaction_id = req->transaction_id;
	rsp.status = NAN_DATAPATH_RSP_STATUS_ERROR;
	rsp.reason = NAN_DATAPATH_DATA_RESPONDER_REQ_FAILED;
	pe_msg.bodyptr = &rsp;
	pe_msg.type = NDP_RESPONDER_RSP;
	if (nan_rx_ops->nan_datapath_event_rx)
		nan_rx_ops->nan_datapath_event_rx(&pe_msg);

	return status;
}

static int target_if_ndp_responder_rsp_handler(ol_scn_t scn, uint8_t *data,
						uint32_t len)
{
	QDF_STATUS status;
	struct wlan_objmgr_psoc *psoc;
	struct wmi_unified *wmi_handle;
	struct scheduler_msg msg = {0};
	struct nan_datapath_responder_rsp *rsp;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null.");
		return -EINVAL;
	}

	rsp = qdf_mem_malloc(sizeof(*rsp));
	if (!rsp)
		return -ENOMEM;

	status = wmi_extract_ndp_responder_rsp(wmi_handle, data, rsp);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		qdf_mem_free(rsp);
		return -EINVAL;
	}

	msg.bodyptr = rsp;
	msg.type = NDP_RESPONDER_RSP;
	msg.callback = target_if_ndp_event_dispatcher;
	msg.flush_callback = target_if_ndp_event_flush_cb;
	target_if_debug("NDP_INITIATOR_RSP sent: %d", msg.type);
	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_ndp_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}

static QDF_STATUS target_if_nan_ndp_end_req(struct nan_datapath_end_req *req)
{
	QDF_STATUS status;
	struct wmi_unified *wmi_handle;
	struct wlan_objmgr_psoc *psoc;
	struct scheduler_msg msg = {0};
	struct wlan_nan_rx_ops *nan_rx_ops;
	struct nan_datapath_end_rsp_event end_rsp = {0};

	if (!req) {
		target_if_err("req is null");
		return QDF_STATUS_E_INVAL;
	}

	psoc = wlan_vdev_get_psoc(req->vdev);
	if (!psoc) {
		target_if_err("psoc is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	nan_rx_ops = nan_psoc_get_rx_ops(psoc);
	if (!nan_rx_ops) {
		target_if_err("nan_rx_ops is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	status = wmi_unified_ndp_end_req_cmd_send(wmi_handle, req);
	if (QDF_IS_STATUS_SUCCESS(status))
		return status;

	end_rsp.vdev = req->vdev;
	msg.type = NDP_END_RSP;
	end_rsp.status = NAN_DATAPATH_RSP_STATUS_ERROR;
	end_rsp.reason = NAN_DATAPATH_END_FAILED;
	end_rsp.transaction_id = req->transaction_id;
	msg.bodyptr = &end_rsp;

	if (nan_rx_ops->nan_datapath_event_rx)
		nan_rx_ops->nan_datapath_event_rx(&msg);

	return status;
}

static int target_if_ndp_end_rsp_handler(ol_scn_t scn, uint8_t *data,
					 uint32_t data_len)
{
	QDF_STATUS status;
	struct wlan_objmgr_psoc *psoc;
	struct wmi_unified *wmi_handle;
	struct scheduler_msg msg = {0};
	struct nan_datapath_end_rsp_event *end_rsp;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null.");
		return -EINVAL;
	}

	end_rsp = qdf_mem_malloc(sizeof(*end_rsp));
	if (!end_rsp)
		return -ENOMEM;

	status = wmi_extract_ndp_end_rsp(wmi_handle, data, end_rsp);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		qdf_mem_free(end_rsp);
		return -EINVAL;
	}

	msg.bodyptr = end_rsp;
	msg.type = NDP_END_RSP;
	msg.callback = target_if_ndp_event_dispatcher;
	msg.flush_callback = target_if_ndp_event_flush_cb;
	target_if_debug("NDP_END_RSP sent: %d", msg.type);
	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_ndp_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}

static QDF_STATUS target_if_nan_ndp_update_config(
				struct nan_datapath_update_config *config)
{
	struct wlan_objmgr_vdev *vdev;
	struct wmi_unified *wmi_handle;
	struct wlan_objmgr_psoc *psoc;

	if (!config) {
		target_if_err("Invalid config.");
		return QDF_STATUS_E_INVAL;
	}

	vdev = config->vdev;
	if (!vdev) {
		target_if_err("vdev object is NULL!");
		return QDF_STATUS_E_INVAL;
	}

	psoc = wlan_vdev_get_psoc(vdev);
	if (!psoc) {
		target_if_err("psoc is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	return wmi_unified_ndp_update_config_cmd_send(wmi_handle, config);
}

static int target_if_ndp_end_ind_handler(ol_scn_t scn, uint8_t *data,
					 uint32_t data_len)
{
	QDF_STATUS status;
	struct wlan_objmgr_psoc *psoc;
	struct wmi_unified *wmi_handle;
	struct scheduler_msg msg = {0};
	struct nan_datapath_end_indication_event *rsp = NULL;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null.");
		return -EINVAL;
	}

	status = wmi_extract_ndp_end_ind(wmi_handle, data, &rsp);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		return -EINVAL;
	}

	rsp->vdev = wlan_objmgr_get_vdev_by_opmode_from_psoc(
			  wmi_handle->soc->wmi_psoc, QDF_NDI_MODE, WLAN_NAN_ID);
	if (!rsp->vdev) {
		target_if_err("vdev is null");
		qdf_mem_free(rsp);
		return -EINVAL;
	}

	msg.bodyptr = rsp;
	msg.type = NDP_END_IND;
	msg.callback = target_if_ndp_event_dispatcher;
	msg.flush_callback = target_if_ndp_event_flush_cb;
	target_if_debug("NDP_END_IND sent: %d", msg.type);
	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_ndp_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}

static int target_if_ndp_sch_update_handler(ol_scn_t scn, uint8_t *data,
					    uint32_t data_len)
{
	QDF_STATUS status;
	struct wlan_objmgr_psoc *psoc;
	struct wmi_unified *wmi_handle;
	struct scheduler_msg msg = {0};
	struct nan_datapath_sch_update_event *rsp;
	uint8_t i;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null.");
		return -EINVAL;
	}

	rsp = qdf_mem_malloc(sizeof(*rsp));
	if (!rsp)
		return -ENOMEM;

	status = wmi_extract_ndp_sch_update(wmi_handle, data, rsp);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		qdf_mem_free(rsp);
		return -EINVAL;
	}

	for (i = 0; i < rsp->num_channels; i++)
		rsp->ch[i].ch_width =
		  target_if_wmi_chan_width_to_phy_ch_width(rsp->ch[i].ch_width);

	msg.bodyptr = rsp;
	msg.type = NDP_SCHEDULE_UPDATE;
	msg.callback = target_if_ndp_event_dispatcher;
	msg.flush_callback = target_if_ndp_event_flush_cb;
	target_if_debug("NDP_SCHEDULE_UPDATE sent: %d", msg.type);
	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_ndp_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}

static QDF_STATUS target_if_nan_end_all_ndps_req(void *req)
{
	struct wlan_objmgr_vdev *vdev;
	struct wlan_objmgr_psoc *psoc;
	struct wmi_unified *wmi_handle;
	uint8_t vdev_id;

	vdev = ((struct nan_datapath_end_all_ndps *)req)->vdev;
	if (!vdev) {
		target_if_err("vdev object is NULL!");
		return QDF_STATUS_E_INVAL;
	}
	vdev_id = wlan_vdev_get_id(vdev);

	psoc = wlan_vdev_get_psoc(vdev);
	if (!psoc) {
		target_if_err("psoc is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	return wmi_unified_terminate_all_ndps_req_cmd(wmi_handle, vdev_id);
}

static int target_if_ndp_host_event_handler(ol_scn_t scn, uint8_t *data,
					    uint32_t data_len)
{
	QDF_STATUS status;
	struct wlan_objmgr_psoc *psoc;
	struct wmi_unified *wmi_handle;
	struct scheduler_msg msg = {0};
	struct nan_datapath_host_event *host_evt = NULL;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null.");
		return -EINVAL;
	}

	host_evt = qdf_mem_malloc(sizeof(*host_evt));
	if (!host_evt)
		return -ENOMEM;

	status = wmi_extract_ndp_host_event(wmi_handle, data, host_evt);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		qdf_mem_free(host_evt);
		return -EINVAL;
	}

	if (!host_evt->vdev) {
		target_if_err("vdev is null");
		qdf_mem_free(host_evt);
		return -EINVAL;
	}

	msg.bodyptr = host_evt;
	msg.type = NDP_HOST_UPDATE;
	msg.callback = target_if_ndp_event_dispatcher;
	msg.flush_callback = target_if_ndp_event_flush_cb;
	target_if_debug("NDP_HOST_UPDATE sent: %d", msg.type);
	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("failed to post msg, status: %d", status);
		target_if_ndp_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
static int target_if_nan_local_schedule_cnf_handler(ol_scn_t scn,
						    uint8_t *data,
						    uint32_t data_len)
{
	QDF_STATUS status;
	struct wlan_objmgr_psoc *psoc;
	struct wmi_unified *wmi_handle;
	struct scheduler_msg msg = {0};
	struct nan_local_sched_rsp *rsp;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return -EINVAL;
	}

	rsp = qdf_mem_malloc(sizeof(*rsp));
	if (!rsp)
		return -ENOMEM;

	status = wmi_extract_nan_local_schedule_cnf(wmi_handle, data, rsp);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		qdf_mem_free(rsp);
		return -EINVAL;
	}

	/* Populate psoc field */
	rsp->psoc = psoc;

	msg.bodyptr = rsp;
	msg.type = NAN_LOCAL_SCHEDULE_RSP;
	msg.callback = target_if_ndp_event_dispatcher;
	msg.flush_callback = target_if_ndp_event_flush_cb;
	target_if_debug("NAN_LOCAL_SCHEDULE_RSP sent: %d", msg.type);
	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("failed to post msg, status: %d", status);
		target_if_ndp_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}

static int target_if_nan_peer_schedule_cnf_handler(ol_scn_t scn,
						   uint8_t *data,
						   uint32_t data_len)
{
	QDF_STATUS status;
	struct wlan_objmgr_psoc *psoc;
	struct wmi_unified *wmi_handle;
	struct scheduler_msg msg = {0};
	struct nan_peer_sched_rsp *rsp;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return -EINVAL;
	}

	rsp = qdf_mem_malloc(sizeof(*rsp));
	if (!rsp)
		return -ENOMEM;

	status = wmi_extract_nan_peer_schedule_cnf(wmi_handle, data, rsp);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		qdf_mem_free(rsp);
		return -EINVAL;
	}

	/* Populate psoc field */
	rsp->psoc = psoc;

	msg.bodyptr = rsp;
	msg.type = NAN_PEER_SCHEDULE_RSP;
	msg.callback = target_if_ndp_event_dispatcher;
	msg.flush_callback = target_if_ndp_event_flush_cb;
	target_if_debug("NAN_PEER_SCHEDULE_RSP sent: %d", msg.type);
	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("failed to post msg, status: %d", status);
		target_if_ndp_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}

static int target_if_nan_peer_params_cnf_handler(ol_scn_t scn,
						 uint8_t *data,
						 uint32_t data_len)
{
	QDF_STATUS status;
	struct wlan_objmgr_psoc *psoc;
	struct wmi_unified *wmi_handle;
	struct scheduler_msg msg = {0};
	struct nan_peer_params_rsp *rsp;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return -EINVAL;
	}

	rsp = qdf_mem_malloc(sizeof(*rsp));
	if (!rsp)
		return -ENOMEM;

	status = wmi_extract_nan_peer_params_cnf(wmi_handle, data, rsp);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		qdf_mem_free(rsp);
		return -EINVAL;
	}

	/* Populate psoc field */
	rsp->psoc = psoc;

	msg.bodyptr = rsp;
	msg.type = NAN_PEER_PARAMS_RSP;
	msg.callback = target_if_ndp_event_dispatcher;
	msg.flush_callback = target_if_ndp_event_flush_cb;
	target_if_debug("NAN_PEER_PARAMS_RSP sent: %d", msg.type);
	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("failed to post msg, status: %d", status);
		target_if_ndp_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}

static QDF_STATUS target_if_nan_local_schedule_req(void *req)
{
	struct nan_local_sched_params *sched_req = req;
	struct wlan_objmgr_psoc *psoc;
	struct wmi_unified *wmi_handle;

	if (!sched_req || !sched_req->psoc) {
		target_if_err("Invalid req or psoc");
		return QDF_STATUS_E_INVAL;
	}

	psoc = sched_req->psoc;

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return QDF_STATUS_E_NULL_VALUE;
	}

	return wmi_unified_nan_local_schedule_cmd_send(wmi_handle, sched_req);
}

static QDF_STATUS target_if_nan_peer_schedule_req(
				struct nan_peer_sched_params *req)
{
	struct wlan_objmgr_psoc *psoc;
	struct wmi_unified *wmi_handle;

	if (!req || !req->psoc) {
		target_if_err("Invalid req or psoc");
		return QDF_STATUS_E_INVAL;
	}

	psoc = req->psoc;

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return QDF_STATUS_E_NULL_VALUE;
	}

	return wmi_unified_nan_peer_schedule_cmd_send(wmi_handle, req);
}

static QDF_STATUS target_if_nan_peer_params_req(
				struct nan_peer_params_req *req)
{
	struct wlan_objmgr_psoc *psoc;
	struct wmi_unified *wmi_handle;

	if (!req || !req->psoc) {
		target_if_err("Invalid req or psoc");
		return QDF_STATUS_E_INVAL;
	}

	psoc = req->psoc;

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return QDF_STATUS_E_NULL_VALUE;
	}

	return wmi_unified_nan_peer_params_cmd_send(wmi_handle, req);
}
#else
static inline QDF_STATUS target_if_nan_local_schedule_req(void *req)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS target_if_nan_peer_schedule_req(
				struct nan_peer_sched_params *req)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS target_if_nan_peer_params_req(
				struct nan_peer_params_req *req)
{
	return QDF_STATUS_E_NOSUPPORT;
}
#endif /* WLAN_FEATURE_NAN && FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE */

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE)
static int target_if_nan_disc_service_rsp_handler(ol_scn_t scn, uint8_t *data,
						  uint32_t len)
{
	struct nan_event_params *nan_rsp;
	struct scheduler_msg msg = {0};
	struct wmi_unified *wmi_handle;
	struct wlan_objmgr_psoc *psoc;
	struct nan_disc_service_rsp_event evt_params;
	QDF_STATUS status;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return -EINVAL;
	}

	status = wmi_extract_nan_disc_service_rsp_event(wmi_handle, data,
							&evt_params);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		return -EINVAL;
	}

	nan_rsp = qdf_mem_malloc(sizeof(*nan_rsp) + sizeof(evt_params));
	if (!nan_rsp)
		return -ENOMEM;

	nan_rsp->buf_len = sizeof(evt_params);
	qdf_mem_copy(nan_rsp->buf, &evt_params, sizeof(evt_params));

	status = wlan_objmgr_psoc_try_get_ref(psoc, WLAN_NAN_ID);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("Failed to obtain psoc ref");
		qdf_mem_free(nan_rsp);
		return -EACCES;
	}
	nan_rsp->psoc = psoc;

	msg.bodyptr = nan_rsp;
	msg.type = nan_event_id_disc_service_rsp;
	msg.callback = target_if_nan_event_dispatcher;
	msg.flush_callback = target_if_nan_event_flush_cb;

	target_if_debug("NAN Event sent: %d", msg.type);
	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("failed to post msg, status: %d", status);
		target_if_nan_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}

static int target_if_nan_disc_match_handler(ol_scn_t scn, uint8_t *data,
					    uint32_t len)
{
	struct nan_event_params *nan_evt;
	struct nan_disc_match_event *match;
	struct scheduler_msg msg = {0};
	struct wmi_unified *wmi_handle;
	struct wlan_objmgr_psoc *psoc;
	struct nan_disc_match_event evt_params;
	size_t var_len, total_size;
	uint8_t *ptr;
	QDF_STATUS status;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return -EINVAL;
	}

	status = wmi_extract_nan_disc_match_event(wmi_handle, data,
						  &evt_params);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		return -EINVAL;
	}

	/*
	 * Allocate a single contiguous block: nan_event_params header +
	 * nan_disc_match_event + all variable-length arrays. Pointer fields
	 * in the embedded struct are fixed up to point into this block so
	 * a single qdf_mem_free(msg->bodyptr) is sufficient.
	 */
	var_len = evt_params.serv_spec_info_len +
		  evt_params.num_cipher_suites * sizeof(*evt_params.cipher_suites) +
		  evt_params.scid_len +
		  evt_params.extra_info_len +
		  evt_params.ies_len;
	total_size = sizeof(*nan_evt) + sizeof(evt_params) + var_len;

	nan_evt = qdf_mem_malloc(total_size);
	if (!nan_evt)
		return -ENOMEM;

	nan_evt->buf_len = sizeof(evt_params) + var_len;
	match = (struct nan_disc_match_event *)nan_evt->buf;
	qdf_mem_copy(match, &evt_params, sizeof(evt_params));

	/* Fix up pointer fields to point into the contiguous tail. */
	ptr = (uint8_t *)match + sizeof(*match);

	if (evt_params.serv_spec_info_len && evt_params.serv_spec_info) {
		qdf_mem_copy(ptr, evt_params.serv_spec_info,
			     evt_params.serv_spec_info_len);
		match->serv_spec_info = ptr;
		ptr += evt_params.serv_spec_info_len;
	} else {
		match->serv_spec_info = NULL;
	}

	if (evt_params.num_cipher_suites && evt_params.cipher_suites) {
		qdf_mem_copy(ptr, evt_params.cipher_suites,
			     evt_params.num_cipher_suites *
			     sizeof(*evt_params.cipher_suites));
		match->cipher_suites = (uint32_t *)ptr;
		ptr += evt_params.num_cipher_suites *
		       sizeof(*evt_params.cipher_suites);
	} else {
		match->cipher_suites = NULL;
	}

	if (evt_params.scid_len && evt_params.scid) {
		qdf_mem_copy(ptr, evt_params.scid, evt_params.scid_len);
		match->scid = ptr;
		ptr += evt_params.scid_len;
	} else {
		match->scid = NULL;
	}

	if (evt_params.extra_info_len && evt_params.extra_info) {
		qdf_mem_copy(ptr, evt_params.extra_info, evt_params.extra_info_len);
		match->extra_info = ptr;
		ptr += evt_params.extra_info_len;
	} else {
		match->extra_info = NULL;
	}

	if (evt_params.ies_len && evt_params.ies) {
		qdf_mem_copy(ptr, evt_params.ies, evt_params.ies_len);
		match->ies = ptr;
	} else {
		match->ies = NULL;
	}

	status = wlan_objmgr_psoc_try_get_ref(psoc, WLAN_NAN_ID);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("Failed to obtain psoc ref");
		qdf_mem_free(nan_evt);
		return -EACCES;
	}
	nan_evt->psoc = psoc;

	msg.bodyptr = nan_evt;
	msg.type = nan_event_id_disc_match;
	msg.callback = target_if_nan_event_dispatcher;
	msg.flush_callback = target_if_nan_event_flush_cb;

	target_if_debug("NAN Match Event sent: %d", msg.type);

	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("failed to post msg, status: %d", status);
		target_if_nan_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}

static int
target_if_nan_disc_req_terminated_handler(ol_scn_t scn, uint8_t *data,
					  uint32_t len)
{
	struct nan_event_params *nan_evt;
	struct scheduler_msg msg = {0};
	struct wmi_unified *wmi_handle;
	struct wlan_objmgr_psoc *psoc;
	struct nan_disc_req_terminated_event evt_params;
	QDF_STATUS status;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return -EINVAL;
	}

	status = wmi_extract_nan_disc_terminated_evt(wmi_handle, data,
						     &evt_params);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		return -EINVAL;
	}

	nan_evt = qdf_mem_malloc(sizeof(*nan_evt) + sizeof(evt_params));
	if (!nan_evt)
		return -ENOMEM;

	nan_evt->buf_len = sizeof(evt_params);
	qdf_mem_copy(nan_evt->buf, &evt_params, sizeof(evt_params));

	status = wlan_objmgr_psoc_try_get_ref(psoc, WLAN_NAN_ID);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("Failed to obtain psoc ref");
		qdf_mem_free(nan_evt);
		return -EACCES;
	}
	nan_evt->psoc = psoc;

	msg.bodyptr = nan_evt;
	msg.type = nan_event_id_disc_service_req_terminated;
	msg.callback = target_if_nan_event_dispatcher;
	msg.flush_callback = target_if_nan_event_flush_cb;

	target_if_debug("NAN Terminated Event sent: %d", msg.type);

	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("failed to post msg, status: %d", status);
		target_if_nan_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}
#else
static inline int
target_if_nan_disc_service_rsp_handler(ol_scn_t scn, uint8_t *data,
					uint32_t len)
{
	return -EINVAL;
}

static inline int
target_if_nan_disc_match_handler(ol_scn_t scn, uint8_t *data, uint32_t len)
{
	return -EINVAL;
}

static inline int
target_if_nan_disc_req_terminated_handler(ol_scn_t scn, uint8_t *data,
					  uint32_t len)
{
	return -EINVAL;
}
#endif /* WLAN_FEATURE_NAN && FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE */

static QDF_STATUS target_if_nan_datapath_req(void *req, uint32_t req_type)
{
	/* send cmd to fw */
	switch (req_type) {
	case NDP_INITIATOR_REQ:
		target_if_nan_ndp_initiator_req(req);
		break;
	case NDP_RESPONDER_REQ:
		target_if_nan_ndp_responder_req(req);
		break;
	case NDP_END_REQ:
		target_if_nan_ndp_end_req(req);
		break;
	case NDP_END_ALL:
		target_if_nan_end_all_ndps_req(req);
		break;
	case NDP_UPDATE_CONFIG:
		target_if_nan_ndp_update_config(req);
		break;
	case NAN_LOCAL_SCHEDULE_REQ:
		target_if_nan_local_schedule_req(req);
		break;
	case NAN_PEER_SCHEDULE_REQ:
		target_if_nan_peer_schedule_req(req);
		break;
	case NAN_PEER_PARAMS_REQ:
		target_if_nan_peer_params_req(req);
		break;
	default:
		target_if_err("invalid req type");
		break;
	}
	return QDF_STATUS_SUCCESS;
}

static QDF_STATUS target_if_nan_generic_req(struct wlan_objmgr_psoc *psoc,
					    void *nan_req)
{
	struct wmi_unified *wmi_handle;

	if (!psoc) {
		target_if_err("psoc is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	if (!nan_req) {
		target_if_err("Invalid req.");
		return QDF_STATUS_E_INVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}
	return wmi_unified_nan_req_cmd(wmi_handle, nan_req);
}

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
static QDF_STATUS target_if_nan_standard_req(struct wlan_objmgr_psoc *psoc,
					     void *nan_req)
{
	struct wmi_unified *wmi_handle;

	if (!psoc) {
		target_if_err("psoc is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}
	if (!nan_req) {
		target_if_err("Invalid req.");
		return QDF_STATUS_E_INVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}
	return wmi_unified_nan_start_req(wmi_handle, nan_req);
}

static QDF_STATUS
target_if_nan_change_conf_req(struct nan_change_conf_req *nan_req)
{
	struct wmi_unified *wmi_handle;
	struct wlan_objmgr_psoc *psoc;

	if (!nan_req) {
		target_if_err("Invalid req.");
		return QDF_STATUS_E_INVAL;
	}
	psoc = nan_req->psoc;

	if (!psoc) {
		target_if_err("psoc is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	if (ucfg_nan_is_fw_support_standard_mode(psoc))
		return wmi_unified_nan_change_conf_req(wmi_handle, nan_req);
	else
		return QDF_STATUS_E_INVAL;
}
#else
static QDF_STATUS target_if_nan_standard_req(struct wlan_objmgr_psoc *psoc,
					     void *nan_req)
{
	return QDF_STATUS_E_INVAL;
}

static QDF_STATUS
target_if_nan_change_conf_req(struct nan_change_conf_req *nan_req)
{
	return QDF_STATUS_E_INVAL;
}
#endif

static QDF_STATUS target_if_nan_disable_req(struct nan_disable_req *nan_req)
{
	struct wmi_unified *wmi_handle;
	struct wlan_objmgr_psoc *psoc;

	if (!nan_req) {
		target_if_err("Invalid req.");
		return QDF_STATUS_E_INVAL;
	}
	psoc = nan_req->psoc;

	if (!psoc) {
		target_if_err("psoc is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	if (ucfg_nan_is_fw_support_standard_mode(psoc))
		return wmi_unified_nan_stop_req_cmd(wmi_handle, nan_req);
	else
		return wmi_unified_nan_disable_req_cmd(wmi_handle, nan_req);
}

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE)
static QDF_STATUS target_if_nan_add_func_req(void *req)
{
	struct nan_add_func_params *nan_req = req;
	struct wmi_unified *wmi_handle;
	struct wlan_objmgr_psoc *psoc;

	if (!nan_req) {
		target_if_err("Invalid req.");
		return QDF_STATUS_E_INVAL;
	}

	if (!nan_req->psoc) {
		target_if_err("psoc is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	psoc = nan_req->psoc;

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	return wmi_unified_nan_add_func_cmd(wmi_handle, nan_req);
}

static QDF_STATUS target_if_nan_del_func_req(void *req)
{
	struct nan_del_func_params *nan_req = req;
	struct wmi_unified *wmi_handle;
	struct wlan_objmgr_psoc *psoc;

	if (!nan_req) {
		target_if_err("Invalid req.");
		return QDF_STATUS_E_INVAL;
	}

	psoc = nan_req->psoc;
	if (!psoc) {
		target_if_err("psoc is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null.");
		return QDF_STATUS_E_NULL_VALUE;
	}

	return wmi_unified_nan_del_func_cmd(wmi_handle, nan_req);
}
#else
static inline QDF_STATUS target_if_nan_add_func_req(void *req)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS target_if_nan_del_func_req(void *req)
{
	return QDF_STATUS_E_NOSUPPORT;
}
#endif /* WLAN_FEATURE_NAN && FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE */

static QDF_STATUS target_if_nan_discovery_req(void *req, uint32_t req_type)
{
	QDF_STATUS status;

	if (!req) {
		target_if_err("Invalid req.");
		return QDF_STATUS_E_INVAL;
	}

	switch (req_type) {
	case NAN_DISABLE_REQ:
		status = target_if_nan_disable_req(req);
		break;
	case NAN_GENERIC_REQ: {
			struct nan_generic_req *nan_req = req;

			status = target_if_nan_generic_req(nan_req->psoc,
							   &nan_req->params);
			break;
		}
	case NAN_ENABLE_REQ: {
			struct nan_enable_req *nan_req = req;
			if (ucfg_nan_is_fw_support_standard_mode(nan_req->psoc))
				status = target_if_nan_standard_req(
								nan_req->psoc,
								nan_req);
			else
				status = target_if_nan_generic_req(
							nan_req->psoc,
							&nan_req->params);
			break;
		}
	case NAN_CHANGE_CONF_REQ:
		status = target_if_nan_change_conf_req(req);
		break;
	case NAN_ADD_FUNC_REQ:
		status = target_if_nan_add_func_req(req);
		break;
	case NAN_DEL_FUNC_REQ:
		status = target_if_nan_del_func_req(req);
		break;
	default:
		target_if_err("Invalid NAN req type");
		status = QDF_STATUS_E_INVAL;
		break;
	}

	return status;
}

void target_if_nan_register_tx_ops(struct wlan_nan_tx_ops *tx_ops)
{
	tx_ops->nan_discovery_req_tx = target_if_nan_discovery_req;
	tx_ops->nan_datapath_req_tx = target_if_nan_datapath_req;
}

void target_if_nan_register_rx_ops(struct wlan_nan_rx_ops *rx_ops)
{
	rx_ops->nan_discovery_event_rx = nan_discovery_event_handler;
	rx_ops->nan_datapath_event_rx = nan_datapath_event_handler;
}

int target_if_nan_rsp_handler(ol_scn_t scn, uint8_t *data, uint32_t len)
{
	struct nan_event_params *nan_rsp, temp_evt_params = {0};
	struct scheduler_msg msg = {0};
	struct wmi_unified *wmi_handle;
	struct wlan_objmgr_psoc *psoc;
	QDF_STATUS status;
	uint8_t *buf_ptr;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return -EINVAL;
	}

	status = wmi_extract_nan_event_rsp(wmi_handle, data, &temp_evt_params,
					   &buf_ptr, wlan_get_nan_config(psoc));
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		return -EINVAL;
	}

	nan_rsp = qdf_mem_malloc(sizeof(*nan_rsp) + temp_evt_params.buf_len);
	if (!nan_rsp)
		return -ENOMEM;

	qdf_mem_copy(nan_rsp, &temp_evt_params, sizeof(*nan_rsp));

	status = wlan_objmgr_psoc_try_get_ref(psoc, WLAN_NAN_ID);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("Failed to obtain psoc ref");
		return -EACCES;
	}

	nan_rsp->psoc = psoc;
	qdf_mem_copy(nan_rsp->buf, buf_ptr, nan_rsp->buf_len);

	msg.bodyptr = nan_rsp;
	msg.type = nan_rsp->evt_type;
	msg.callback = target_if_nan_event_dispatcher;
	msg.flush_callback = target_if_nan_event_flush_cb;
	target_if_debug("NAN Event sent: %d", msg.type);
	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("failed to post msg, status: %d", status);
		target_if_nan_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}

#if defined(WLAN_FEATURE_NAN) && \
	(defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE) || \
	 defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE))
/**
 * target_if_nan_join_cluster_event_handler() - Handler for NAN cluster events
 * @scn: scn handle
 * @data: event data buffer
 * @datalen: length of event data
 *
 * This function handles both WMI_NAN_JOINED_CLUSTER_EVENTID and
 * WMI_NAN_STARTED_CLUSTER_EVENTID events from firmware.
 *
 * Return: 0 on success, negative error code on failure
 */
static
int target_if_nan_join_cluster_event_handler(ol_scn_t scn,
					      uint8_t *data,
					      uint32_t datalen)
{
	struct wlan_objmgr_psoc *psoc;
	struct nan_event_params *nan_evt;
	struct nan_cluster_event *cluster_event;
	struct scheduler_msg msg = {0};
	wmi_unified_t wmi_handle;
	QDF_STATUS status;

	if (!scn || !data) {
		target_if_err("Invalid parameters");
		return -EINVAL;
	}

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return -EINVAL;
	}

	nan_evt = qdf_mem_malloc(sizeof(*nan_evt) + sizeof(*cluster_event));
	if (!nan_evt)
		return -ENOMEM;

	cluster_event = (struct nan_cluster_event *)nan_evt->buf;
	cluster_event->event_type = NAN_CLUSTER_EVENT_JOINED;

	status = wmi_extract_nan_cluster_event(wmi_handle, data, cluster_event);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("Failed to extract cluster event: %d", status);
		qdf_mem_free(nan_evt);
		return qdf_status_to_os_return(status);
	}

	status = wlan_objmgr_psoc_try_get_ref(psoc, WLAN_NAN_ID);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("Failed to obtain psoc ref");
		qdf_mem_free(nan_evt);
		return -EACCES;
	}

	nan_evt->psoc = psoc;
	nan_evt->evt_type = nan_event_id_cluster_joined;
	nan_evt->vdev_id = cluster_event->vdev_id;
	nan_evt->buf_len = sizeof(*cluster_event);

	msg.bodyptr = nan_evt;
	msg.type = nan_evt->evt_type;
	msg.callback = target_if_nan_event_dispatcher;
	msg.flush_callback = target_if_nan_event_flush_cb;

	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("failed to post msg, status: %d", status);
		target_if_nan_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}

/**
 * target_if_nan_start_cluster_event_handler() - Handler for NAN cluster events
 * @scn: scn handle
 * @data: event data buffer
 * @datalen: length of event data
 *
 * This function handles both WMI_NAN_JOINED_CLUSTER_EVENTID and
 * WMI_NAN_STARTED_CLUSTER_EVENTID events from firmware.
 *
 * Return: 0 on success, negative error code on failure
 */
static
int target_if_nan_start_cluster_event_handler(ol_scn_t scn,
					       uint8_t *data,
					       uint32_t datalen)
{
	struct wlan_objmgr_psoc *psoc;
	struct nan_event_params *nan_evt;
	struct nan_cluster_event *cluster_event;
	struct scheduler_msg msg = {0};
	wmi_unified_t wmi_handle;
	QDF_STATUS status;

	if (!scn || !data) {
		target_if_err("Invalid parameters");
		return -EINVAL;
	}

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return -EINVAL;
	}

	nan_evt = qdf_mem_malloc(sizeof(*nan_evt) + sizeof(*cluster_event));
	if (!nan_evt)
		return -ENOMEM;

	cluster_event = (struct nan_cluster_event *)nan_evt->buf;
	cluster_event->event_type = NAN_CLUSTER_EVENT_STARTED;

	status = wmi_extract_nan_cluster_event(wmi_handle, data, cluster_event);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("Failed to extract cluster event: %d", status);
		qdf_mem_free(nan_evt);
		return qdf_status_to_os_return(status);
	}

	status = wlan_objmgr_psoc_try_get_ref(psoc, WLAN_NAN_ID);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("Failed to obtain psoc ref");
		qdf_mem_free(nan_evt);
		return -EACCES;
	}

	nan_evt->psoc = psoc;
	nan_evt->evt_type = nan_event_id_cluster_started;
	nan_evt->vdev_id = cluster_event->vdev_id;
	nan_evt->buf_len = sizeof(*cluster_event);

	msg.bodyptr = nan_evt;
	msg.type = nan_evt->evt_type;
	msg.callback = target_if_nan_event_dispatcher;
	msg.flush_callback = target_if_nan_event_flush_cb;

	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF,
					QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("failed to post msg, status: %d", status);
		target_if_nan_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}
#endif /* WLAN_FEATURE_NAN && (STANDARD_MODE || OFFLOAD_MODE) */

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
/**
 * target_if_nan_next_dw_info_event_handler() - Handler for NAN next DW info event
 * @scn: Opaque SOC handle
 * @data: Event data from firmware
 * @datalen: Length of event data
 *
 * This function handles the WMI_NAN_NEXT_DW_INFO_EVENTID event from firmware
 * and forwards it to the UMAC layer for further processing.
 *
 * Return: 0 on success, negative error code on failure
 */
static int target_if_nan_next_dw_info_event_handler(ol_scn_t scn, uint8_t *data,
						    uint32_t datalen)
{
	struct wlan_objmgr_psoc *psoc;
	struct wlan_objmgr_vdev *vdev;
	struct nan_next_dw_info_event event;
	QDF_STATUS status;
	wmi_unified_t wmi_handle;
	struct nan_psoc_priv_obj *nan_psoc_obj;

	if (!scn || !data) {
		target_if_err("Invalid parameters");
		return -EINVAL;
	}

	psoc = target_if_get_psoc_from_scn_hdl(scn);

	nan_psoc_obj = nan_get_psoc_priv_obj(psoc);
	if (!nan_psoc_obj) {
		target_if_err("nan PSOC is NULL");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("WMI handle is NULL");
		return -EINVAL;
	}

	/* Extract event parameters from WMI */
	qdf_mem_zero(&event, sizeof(event));
	status = wmi_extract_nan_next_dw_info(wmi_handle, data, &event);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("Failed to extract NAN next DW info: %d", status);
		return -EINVAL;
	}

	vdev = wlan_objmgr_get_vdev_by_id_from_psoc(psoc, event.vdev_id,
                                                    WLAN_NAN_ID);
	if (!vdev) {
		target_if_err("vdev is null");
		return -EINVAL;
        }

	if (!nan_psoc_obj->cb_obj.os_if_nan_next_dw_notif_handler) {
		target_if_err("function handler is null");
		wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);
		return -EINVAL;
	}

	nan_psoc_obj->cb_obj.os_if_nan_next_dw_notif_handler(vdev, &event);

	wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);

	return qdf_status_to_os_return(status);
}

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
static int target_if_ndp_channel_info_handler(ol_scn_t scn, uint8_t *data,
				       uint32_t data_len)
{
	QDF_STATUS status;
	struct wlan_objmgr_psoc *psoc;
	struct wmi_unified *wmi_handle;
	struct scheduler_msg msg = {0};
	struct nan_ndp_channel_info_event *ev;
	uint8_t i;

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is null");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return -EINVAL;
	}

	ev = qdf_mem_malloc(sizeof(*ev));
	if (!ev)
		return -ENOMEM;

	qdf_mem_zero(ev, sizeof(*ev));
	status = wmi_extract_ndp_channel_info(wmi_handle, data, ev);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("parsing of event failed, %d", status);
		qdf_mem_free(ev);
		return -EINVAL;
	}

	for (i = 0; i < ev->num_channels; i++)
		ev->ch[i].ch_width =
		  target_if_wmi_chan_width_to_phy_ch_width(ev->ch[i].ch_width);

	msg.bodyptr = ev;
	msg.type = NDP_CHANNEL_INFO;
	msg.callback = target_if_ndp_event_dispatcher;
	msg.flush_callback = target_if_ndp_event_flush_cb;
	target_if_debug("NDP_CHANNEL_INFO sent: vdev_id=%d, num_channels=%d",
			wlan_vdev_get_id(ev->vdev), ev->num_channels);
	status = scheduler_post_message(QDF_MODULE_ID_TARGET_IF,
				QDF_MODULE_ID_TARGET_IF,
				QDF_MODULE_ID_TARGET_IF, &msg);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_ndp_event_flush_cb(&msg);
		return -EINVAL;
	}

	return 0;
}
#endif

/**
 * target_if_nan_dfs_channel_availability_event_handler() - Handler for NAN
 *     DFS channel availability indication event
 * @scn: Opaque SOC handle
 * @data: Event data from firmware
 * @datalen: Length of event data
 *
 * This function handles the WMI_NAN_DFS_CHANNEL_AVAILABILITY_IND_EVENTID
 * event from firmware and forwards it to the OS-IF layer.
 *
 * Return: 0 on success, negative error code on failure
 */
static int
target_if_nan_dfs_channel_availability_event_handler(ol_scn_t scn,
						     uint8_t *data,
						     uint32_t datalen)
{
	struct wlan_objmgr_psoc *psoc;
	struct wlan_objmgr_vdev *vdev;
	struct nan_dfs_channel_availability_ind event;
	QDF_STATUS status;
	wmi_unified_t wmi_handle;
	struct nan_psoc_priv_obj *nan_psoc_obj;

	if (!scn || !data) {
		target_if_err("Invalid parameters");
		return -EINVAL;
	}

	psoc = target_if_get_psoc_from_scn_hdl(scn);
	if (!psoc) {
		target_if_err("psoc is NULL");
		return -EINVAL;
	}

	nan_psoc_obj = nan_get_psoc_priv_obj(psoc);
	if (!nan_psoc_obj) {
		target_if_err("nan PSOC priv obj is NULL");
		return -EINVAL;
	}

	wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);
	if (!wmi_handle) {
		target_if_err("WMI handle is NULL");
		return -EINVAL;
	}

	qdf_mem_zero(&event, sizeof(event));
	status = wmi_extract_nan_dfs_channel_availability_ind(wmi_handle,
							      data, &event);
	if (QDF_IS_STATUS_ERROR(status)) {
		target_if_err("Failed to extract NAN DFS channel availability ind: %d",
			      status);
		return -EINVAL;
	}

	vdev = wlan_objmgr_get_vdev_by_id_from_psoc(psoc, event.vdev_id,
						    WLAN_NAN_ID);
	if (!vdev) {
		target_if_err("vdev is null for vdev_id %u", event.vdev_id);
		return -EINVAL;
	}

	if (!nan_psoc_obj->cb_obj.os_if_nan_dfs_channel_availability_handler) {
		target_if_err("os_if_nan_dfs_channel_availability_handler is null");
		wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);
		return -EINVAL;
	}

	nan_psoc_obj->cb_obj.os_if_nan_dfs_channel_availability_handler(
							vdev, &event);

	wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);

	return qdf_status_to_os_return(status);
}
#endif /* WLAN_FEATURE_NAN && FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE */

#if defined(WLAN_FEATURE_NAN) && \
	(defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE) || \
	 defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE))
/**
 * target_if_deregister_nan_common_mode_event_handler() - Deregister NAN
 *      events common to standard and offload mode
 * @psoc: psoc pointer
 *
 * This function deregisters the NAN events that are handled identically by
 * both NAN standard mode and NAN offload mode, and hence must stay
 * registered as long as either mode is enabled.
 *
 * Return: QDF_STATUS_SUCCESS on success, QDF_STATUS_E_* on failure
 */
static QDF_STATUS
target_if_deregister_nan_common_mode_event_handler(
					struct wlan_objmgr_psoc *psoc)
{
	QDF_STATUS ret, status = QDF_STATUS_SUCCESS;
	wmi_unified_t handle = get_wmi_unified_hdl_from_psoc(psoc);

	if (!handle) {
		target_if_err("handle is NULL");
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_unregister_event_handler(
					handle,
					wmi_nan_joined_cluster_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(handle,
					     wmi_nan_started_cluster_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(
					handle,
					wmi_nan_disable_rsp_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(
					handle,
					wmi_nan_disable_ind_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(handle,
						   wmi_nan_enable_rsp_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	return status;
}

/**
 * target_if_register_nan_common_mode_event_handler() - Register NAN events
 *      common to standard and offload mode
 * @psoc: psoc pointer
 *
 * This function registers the NAN events that are handled identically by
 * both NAN standard mode and NAN offload mode, and hence must be enabled
 * whenever either mode is enabled.
 *
 * Return: QDF_STATUS_SUCCESS on success, QDF_STATUS_E_* on failure
 */
static QDF_STATUS
target_if_register_nan_common_mode_event_handler(
					struct wlan_objmgr_psoc *psoc)
{
	QDF_STATUS ret;
	wmi_unified_t handle = get_wmi_unified_hdl_from_psoc(psoc);

	if (!handle) {
		target_if_err("handle is NULL");
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(
				handle, wmi_nan_joined_cluster_event_id,
				target_if_nan_join_cluster_event_handler,
				WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		target_if_nan_deregister_events(psoc);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(
				handle, wmi_nan_started_cluster_event_id,
				target_if_nan_start_cluster_event_handler,
				WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		target_if_nan_deregister_events(psoc);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(
					handle,
					wmi_nan_disable_rsp_event_id,
					target_if_nan_disable_rsp_handler,
					WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(
					handle,
					wmi_nan_disable_ind_event_id,
					target_if_nan_disable_ind_handler,
					WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(
					handle,
					wmi_nan_enable_rsp_event_id,
					target_if_nan_enable_rsp_handler,
					WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		return QDF_STATUS_E_FAILURE;
	}

	return QDF_STATUS_SUCCESS;
}
#else
static inline QDF_STATUS
target_if_register_nan_common_mode_event_handler(
					struct wlan_objmgr_psoc *psoc)
{
	return QDF_STATUS_SUCCESS;
}

static inline QDF_STATUS
target_if_deregister_nan_common_mode_event_handler(
					struct wlan_objmgr_psoc *psoc)
{
	return QDF_STATUS_SUCCESS;
}
#endif /* WLAN_FEATURE_NAN && (STANDARD_MODE || OFFLOAD_MODE) */

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
/**
 * target_if_deregister_nan_std_mode_event_handler() - Deregister NAN std mode
 *						       events
 * @psoc: psoc pointer
 *
 * This function deregisters nan std mode events.
 *
 * Return: QDF_STATUS_SUCCESS on success, QDF_STATUS_E_* on failure
 */
static QDF_STATUS
target_if_deregister_nan_std_mode_event_handler(struct wlan_objmgr_psoc *psoc)
{
	QDF_STATUS ret, status = QDF_STATUS_SUCCESS;
	wmi_unified_t handle = get_wmi_unified_hdl_from_psoc(psoc);

	if (!handle) {
		target_if_err("handle is NULL");
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_unregister_event_handler(
						handle,
						wmi_nan_next_dw_info_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(
				handle,
				wmi_nan_dfs_channel_availability_ind_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(
					handle,
					wmi_nan_local_schedule_cnf_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(
					handle,
					wmi_nan_peer_schedule_cnf_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(
					handle,
					wmi_nan_peer_params_cnf_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(handle,
				wmi_ndp_channel_info_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	return status;
}


/**
 * target_if_register_nan_std_mode_event_handler() - Register NAN std mode
 *						     events
 * @psoc: psoc pointer
 *
 * This function registers nan std mode events.
 *
 * Return: QDF_STATUS_SUCCESS on success, QDF_STATUS_E_* on failure
 */
static QDF_STATUS
target_if_register_nan_std_mode_event_handler(struct wlan_objmgr_psoc *psoc)
{
	QDF_STATUS ret;
	wmi_unified_t handle = get_wmi_unified_hdl_from_psoc(psoc);

	if (!handle) {
		target_if_err("handle is NULL");
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(
				handle, wmi_nan_next_dw_info_event_id,
				target_if_nan_next_dw_info_event_handler,
				WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		target_if_nan_deregister_events(psoc);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(
				handle,
				wmi_nan_local_schedule_cnf_event_id,
				target_if_nan_local_schedule_cnf_handler,
				WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		target_if_nan_deregister_events(psoc);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(
			handle, wmi_nan_dfs_channel_availability_ind_event_id,
			target_if_nan_dfs_channel_availability_event_handler,
			WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		target_if_nan_deregister_events(psoc);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(
				handle,
				wmi_nan_peer_schedule_cnf_event_id,
				target_if_nan_peer_schedule_cnf_handler,
				WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		target_if_nan_deregister_events(psoc);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(
				handle,
				wmi_nan_peer_params_cnf_event_id,
				target_if_nan_peer_params_cnf_handler,
				WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		target_if_nan_deregister_events(psoc);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(handle,
		wmi_ndp_channel_info_event_id,
		target_if_ndp_channel_info_handler,
		WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		target_if_nan_deregister_events(psoc);
		return QDF_STATUS_E_FAILURE;
	}

	return QDF_STATUS_SUCCESS;
}
#else
static inline QDF_STATUS
target_if_register_nan_std_mode_event_handler(struct wlan_objmgr_psoc *psoc)
{
	return QDF_STATUS_SUCCESS;
}

static inline QDF_STATUS
target_if_deregister_nan_std_mode_event_handler(struct wlan_objmgr_psoc *psoc)
{
	return QDF_STATUS_SUCCESS;
}
#endif /* WLAN_FEATURE_NAN && FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE */

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE)
/**
 * target_if_register_nan_disc_offload_event_handler() - Register NAN
 *						disc offload events
 * @psoc: psoc pointer
 *
 * This function registers nan disc offload mode events.
 *
 * Return: QDF_STATUS_SUCCESS on success, QDF_STATUS_E_* on failure
 */
static QDF_STATUS
target_if_register_nan_disc_offload_event_handler(struct wlan_objmgr_psoc *psoc)
{
	QDF_STATUS ret;
	wmi_unified_t handle = get_wmi_unified_hdl_from_psoc(psoc);

	if (!handle) {
		target_if_err("handle is NULL");
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler
			(handle, wmi_nan_disc_service_rsp_event_id,
			 target_if_nan_disc_service_rsp_handler,
			 WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("Failed to register disc service rsp handler: %d",
			      ret);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler
			(handle, wmi_nan_disc_match_event_id,
			 target_if_nan_disc_match_handler, WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("Failed to register disc match handler: %d", ret);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler
			(handle, wmi_nan_disc_req_terminated_event_id,
			 target_if_nan_disc_req_terminated_handler,
			 WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("Failed to register disc terminated handler: %d",
			      ret);
		return QDF_STATUS_E_FAILURE;
	}

	return QDF_STATUS_SUCCESS;
}

/**
 * target_if_deregister_nan_disc_offload_event_handler() - Deregister NAN
 *						disc offload events
 * @psoc: psoc pointer
 *
 * This function deregisters nan disc offload mode events.
 *
 * Return: QDF_STATUS_SUCCESS on success, QDF_STATUS_E_* on failure
 */
static QDF_STATUS
target_if_deregister_nan_disc_offload_event_handler(struct wlan_objmgr_psoc *psoc)
{
	QDF_STATUS ret, status = QDF_STATUS_SUCCESS;
	wmi_unified_t handle = get_wmi_unified_hdl_from_psoc(psoc);

	if (!handle) {
		target_if_err("handle is NULL");
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_unregister_event_handler(handle,
				wmi_nan_disc_match_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(handle,
				wmi_nan_disc_service_rsp_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(handle,
				wmi_nan_disc_req_terminated_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	return status;
}
#else
static inline QDF_STATUS
target_if_register_nan_disc_offload_event_handler(struct wlan_objmgr_psoc *psoc)
{
	return QDF_STATUS_SUCCESS;
}

static inline QDF_STATUS
target_if_deregister_nan_disc_offload_event_handler(struct wlan_objmgr_psoc *psoc)
{
	return QDF_STATUS_SUCCESS;
}
#endif /* WLAN_FEATURE_NAN && FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE */

QDF_STATUS target_if_nan_register_events(struct wlan_objmgr_psoc *psoc)
{
	QDF_STATUS ret;
	wmi_unified_t handle = get_wmi_unified_hdl_from_psoc(psoc);

	if (!handle) {
		target_if_err("handle is NULL");
		return QDF_STATUS_E_FAILURE;
	}

	/* Register for nan response event */
	ret = wmi_unified_register_event_handler(handle, wmi_nan_event_id,
						 target_if_nan_rsp_handler,
						 WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(handle,
		wmi_ndp_initiator_rsp_event_id,
		target_if_ndp_initiator_rsp_handler,
		WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(handle, wmi_nan_dmesg_event_id,
						 target_if_nan_dmesg_handler,
						 WMI_RX_WORK_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		target_if_nan_deregister_events(psoc);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(handle,
		wmi_ndp_indication_event_id,
		target_if_ndp_ind_handler,
		WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		target_if_nan_deregister_events(psoc);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(handle,
		wmi_ndp_confirm_event_id,
		target_if_ndp_confirm_handler,
		WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		target_if_nan_deregister_events(psoc);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(handle,
		wmi_ndp_responder_rsp_event_id,
		target_if_ndp_responder_rsp_handler,
		WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		target_if_nan_deregister_events(psoc);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(handle,
		wmi_ndp_end_indication_event_id,
		target_if_ndp_end_ind_handler,
		WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		target_if_nan_deregister_events(psoc);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(handle,
		wmi_ndp_end_rsp_event_id,
		target_if_ndp_end_rsp_handler,
		WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		target_if_nan_deregister_events(psoc);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(handle,
		wmi_ndl_schedule_update_event_id,
		target_if_ndp_sch_update_handler,
		WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		target_if_nan_deregister_events(psoc);
		return QDF_STATUS_E_FAILURE;
	}

	ret = wmi_unified_register_event_handler(handle, wmi_ndp_event_id,
					       target_if_ndp_host_event_handler,
					       WMI_RX_UMAC_CTX);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event registration failed, ret: %d", ret);
		target_if_nan_deregister_events(psoc);
		return QDF_STATUS_E_FAILURE;
	}

	ret = target_if_register_nan_common_mode_event_handler(psoc);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("NAN common mode event registration failed, ret: %d", ret);
		return QDF_STATUS_E_FAILURE;
	}

	ret = target_if_register_nan_std_mode_event_handler(psoc);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("NAN standard mode event registration failed, ret: %d", ret);
		return QDF_STATUS_E_FAILURE;
	}

	ret = target_if_register_nan_disc_offload_event_handler(psoc);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("NAN disc offload event registration failed, ret: %d",
			      ret);
		return QDF_STATUS_E_FAILURE;
	}

	return QDF_STATUS_SUCCESS;
}

QDF_STATUS target_if_nan_deregister_events(struct wlan_objmgr_psoc *psoc)
{
	QDF_STATUS ret, status = QDF_STATUS_SUCCESS;
	wmi_unified_t handle = get_wmi_unified_hdl_from_psoc(psoc);

	if (!handle) {
		target_if_err("handle is NULL");
		return QDF_STATUS_E_FAILURE;
	}
	ret = target_if_deregister_nan_disc_offload_event_handler(psoc);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(handle,
				wmi_ndl_schedule_update_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(handle,
				wmi_ndp_end_rsp_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(handle,
				wmi_ndp_end_indication_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(handle,
				wmi_ndp_responder_rsp_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(handle,
				wmi_ndp_confirm_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(handle,
				wmi_ndp_indication_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(handle,
						   wmi_nan_dmesg_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(handle,
				wmi_ndp_initiator_rsp_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = wmi_unified_unregister_event_handler(handle, wmi_ndp_event_id);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("wmi event deregistration failed, ret: %d", ret);
		status = ret;
	}
	ret = target_if_deregister_nan_common_mode_event_handler(psoc);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("NAN common mode event deregistration failed, ret: %d", ret);
		status = ret;
	}

	ret = target_if_deregister_nan_std_mode_event_handler(psoc);
	if (QDF_IS_STATUS_ERROR(ret)) {
		target_if_err("NAN standard mode event deregistration failed, ret: %d", ret);
		status = ret;
	}

	if (QDF_IS_STATUS_ERROR(status))
		return QDF_STATUS_E_FAILURE;
	else
		return QDF_STATUS_SUCCESS;
}

void target_if_nan_set_vdev_feature_config(struct wlan_objmgr_psoc *psoc,
					   uint8_t vdev_id)
{
	QDF_STATUS status;
	uint32_t nan_features;
	struct vdev_set_params param;
	wmi_unified_t wmi_handle = get_wmi_unified_hdl_from_psoc(psoc);

	if (!wmi_handle) {
		target_if_err("Invalid wmi handle");
		return;
	}

	if (!target_if_is_vdev_valid(vdev_id)) {
		target_if_err("vdev_id: %d is invalid, reject the req: param id %d",
			      vdev_id,
			      wmi_vdev_param_enable_disable_nan_config_features);
		return;
	}

	ucfg_get_nan_feature_config(psoc, &nan_features);
	target_if_debug("vdev_id:%d NAN features:0x%x", vdev_id, nan_features);

	param.vdev_id = vdev_id;
	param.param_id = wmi_vdev_param_enable_disable_nan_config_features;
	param.param_value = nan_features;

	status = wmi_unified_vdev_set_param_send(wmi_handle, &param);
	if (QDF_IS_STATUS_ERROR(status))
		target_if_err("failed to set NAN_CONFIG_FEATURES(status = %d)",
			      status);
}

#if defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE) && defined(WLAN_FEATURE_NAN)
bool target_if_nan_is_fw_support_standard_mode(struct wlan_objmgr_psoc *psoc)
{
	wmi_unified_t wmi_handle = lmac_get_wmi_unified_hdl(psoc);

	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return false;
	}

	return wmi_service_enabled(wmi_handle,
				   wmi_service_nan_standard_mode_support);
}

bool target_if_nan_is_fw_support_ap_assisted_dfs(struct wlan_objmgr_psoc *psoc)
{
	wmi_unified_t wmi_handle = lmac_get_wmi_unified_hdl(psoc);

	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return false;
	}

	return wmi_service_enabled(
			wmi_handle,
			wmi_service_nan_ap_assisted_dfs_operation_support);
}

QDF_STATUS target_if_nan_set_device_caps(struct wlan_objmgr_psoc *psoc,
					 struct nan_capabilities *caps)
{
	struct device_nan_capabilities *device_caps;
	struct target_psoc_info *tgt_hdl;

	tgt_hdl = wlan_psoc_get_tgt_if_handle(psoc);
	if (!tgt_hdl) {
		target_if_err("tgt_hdl is null");
		return QDF_STATUS_E_NULL_VALUE;
	}

	device_caps = &tgt_hdl->info.service_ext2_param.nan_caps;

	QDF_SET_BITS(caps->flags, NAN_FLAGS_CONFIGURABLE_SYNC_BIT,
		     NAN_CONFIGURATION_BIT_NUM, NAN_SET_CONFIGURATION_FLAG);
	QDF_SET_BITS(caps->flags, NAN_FLAGS_USERSPACE_DE_BIT,
		     NAN_CONFIGURATION_BIT_NUM, NAN_SET_CONFIGURATION_FLAG);

	QDF_SET_BITS(caps->op_mode, NAN_VHT_OPMODE_BIT,
		     NAN_CONFIGURATION_BIT_NUM, device_caps->vht_phy_mode);
	QDF_SET_BITS(caps->op_mode, NAN_HE_OPMODE_BIT,
		     NAN_CONFIGURATION_BIT_NUM, device_caps->he_phy_mode);
	QDF_SET_BITS(caps->op_mode, NAN_HE_VHT_80_80_OPMODE_BIT,
		     NAN_CONFIGURATION_BIT_NUM, device_caps->he_vht_80_80);
	QDF_SET_BITS(caps->op_mode, NAN_HE_VHT_160_OPMODE_BIT,
		     NAN_CONFIGURATION_BIT_NUM, device_caps->he_vht_160);

	QDF_SET_BITS(caps->n_antennas, NAN_TX_ANT_BIT,
		     NAN_CONFIGURATION_BIT_ANTENNA_NUM,
		     device_caps->num_tx_ant);
	QDF_SET_BITS(caps->n_antennas, NAN_RX_ANT_BIT,
		     NAN_CONFIGURATION_BIT_ANTENNA_NUM,
		     device_caps->num_rx_ant);

	caps->max_channel_switch_time = device_caps->max_chan_switch_time;
	QDF_SET_BITS(caps->dev_capabilities, NAN_S3_SUPPORT_BIT,
		     NAN_CONFIGURATION_BIT_NUM, device_caps->s3_support);

	return QDF_STATUS_SUCCESS;
}
#endif /* FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE && WLAN_FEATURE_NAN */

#if defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE) && defined(WLAN_FEATURE_NAN)
bool target_if_nan_is_fw_support_offload_mode(struct wlan_objmgr_psoc *psoc)
{
	wmi_unified_t wmi_handle = lmac_get_wmi_unified_hdl(psoc);

	if (!wmi_handle) {
		target_if_err("wmi_handle is null");
		return false;
	}

	return wmi_service_enabled(wmi_handle,
				   wmi_service_nan_offload_mode_support);
}
#endif /* FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE && WLAN_FEATURE_NAN */
