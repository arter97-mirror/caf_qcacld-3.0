/*
 * Copyright (c) 2016-2021 The Linux Foundation. All rights reserved.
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
 * DOC: defines nan component os interface APIs
 */

#include "osif_sync.h"
#include "qdf_str.h"
#include "qdf_trace.h"
#include "qdf_types.h"
#include "os_if_nan.h"
#include "wlan_nan_api.h"
#include "nan_ucfg_api.h"
#include "nan_public_structs.h"
#include "wlan_osif_priv.h"
#include <net/cfg80211.h>
#include "wlan_cfg80211.h"
#include "wlan_objmgr_psoc_obj.h"
#include "wlan_objmgr_pdev_obj.h"
#include "wlan_objmgr_vdev_obj.h"
#include "wlan_utility.h"
#include "wlan_osif_request_manager.h"
#include "wlan_mlme_ucfg_api.h"
#include "wlan_tdls_ucfg_api.h"
#include "wlan_cmn_ieee80211.h"

#define NAN_CMD_MAX_SIZE 2048

/* NLA policy */
const struct nla_policy nan_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NAN_PARAMS_MAX + 1] = {
	[QCA_WLAN_VENDOR_ATTR_NAN_CMD_DATA] = {
						.type = NLA_BINARY,
						.len = NAN_CMD_MAX_SIZE
	},
	[QCA_WLAN_VENDOR_ATTR_NAN_SUBCMD_TYPE] = {
						.type = NLA_U32,
						.len = sizeof(uint32_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NAN_DISC_24GHZ_BAND_FREQ] = {
						.type = NLA_U32,
						.len = sizeof(uint32_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NAN_DISC_5GHZ_BAND_FREQ] = {
						.type = NLA_U32,
						.len = sizeof(uint32_t)
	},
};

/* NLA policy */
const struct nla_policy vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_PARAMS_MAX + 1] = {
	[QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD] = {
						.type = NLA_U32,
						.len = sizeof(uint32_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID] = {
						.type = NLA_U16,
						.len = sizeof(uint16_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_IFACE_STR] = {
						.type = NLA_NUL_STRING,
						.len = IFNAMSIZ - 1
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_SERVICE_INSTANCE_ID] = {
						.type = NLA_U32,
						.len = sizeof(uint32_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL] = {
						.type = NLA_U32,
						.len = sizeof(uint32_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_PEER_DISCOVERY_MAC_ADDR] =
						VENDOR_NLA_POLICY_MAC_ADDR,
	[QCA_WLAN_VENDOR_ATTR_NDP_CONFIG_SECURITY] = {
						.type = NLA_U16,
						.len = sizeof(uint16_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_CONFIG_QOS] = {
						.type = NLA_U32,
						.len = sizeof(uint32_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_APP_INFO] = {
						.type = NLA_BINARY,
						.len = NDP_APP_INFO_LEN
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID] = {
						.type = NLA_U32,
						.len = sizeof(uint32_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_RESPONSE_CODE] = {
						.type = NLA_U32,
						.len = sizeof(uint32_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_NDI_MAC_ADDR] = {
						.type = NLA_BINARY,
						.len = QDF_MAC_ADDR_SIZE
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID_ARRAY] = {
						.type = NLA_BINARY,
						.len = NDP_NUM_INSTANCE_ID
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL_CONFIG] = {
						.type = NLA_U32,
						.len = sizeof(uint32_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_CSID] = {
						.type = NLA_U32,
						.len = sizeof(uint32_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_PMK] = {
						.type = NLA_BINARY,
						.len = NDP_PMK_LEN
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_SCID] = {
						.type = NLA_BINARY,
						.len = NDP_SCID_BUF_LEN
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_DRV_RESPONSE_STATUS_TYPE] = {
						.type = NLA_U32,
						.len = sizeof(uint32_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_DRV_RETURN_VALUE] = {
						.type = NLA_U32,
						.len = sizeof(uint32_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_PASSPHRASE] = {
						.type = NLA_BINARY,
						.len = NAN_PASSPHRASE_MAX_LEN
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_SERVICE_NAME] = {
						.type = NLA_BINARY,
						.len = NAN_MAX_SERVICE_NAME_LEN
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL_INFO] = {
						.type = NLA_BINARY,
						.len = NAN_CH_INFO_MAX_LEN
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_NSS] = {
						.type = NLA_U32,
						.len = sizeof(uint32_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_IPV6_ADDR] =
				VENDOR_NLA_POLICY_IPV6_ADDR,
	[QCA_WLAN_VENDOR_ATTR_NDP_TRANSPORT_PORT] = {
						.type = NLA_U16,
						.len = sizeof(uint16_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_TRANSPORT_PROTOCOL] = {
						.type = NLA_U8,
						.len = sizeof(uint8_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_SERVICE_ID] = {
						.type = NLA_U8,
						.len = NDP_SERVICE_ID_LEN
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_CSIA_CAPABILITIES] = {
						.type = NLA_U8,
						.len = sizeof(uint8_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_GTK_REQUIRED] = {
						.type = NLA_FLAG,
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_MAX_LATENCY_MS] = {
						.type = NLA_U32,
						.len = sizeof(uint32_t)
	},
	[QCA_WLAN_VENDOR_ATTR_NDP_TPUT] = {
						.type = NLA_U32,
						.len = sizeof(uint32_t)
	},
};

/**
 * os_if_get_ndi_vdev_by_ifname_cb() - callback function to return vdev object
 * from psoc matching given interface name
 * @psoc: psoc object
 * @obj: object used to iterate the callback function
 * @arg: return argument which will be filled by the function
 *
 * Return : NULL
 */
static void os_if_get_ndi_vdev_by_ifname_cb(struct wlan_objmgr_psoc *psoc,
					    void *obj, void *arg)
{
	struct wlan_objmgr_vdev *vdev = obj;
	struct ndi_find_vdev_filter *filter = arg;
	struct vdev_osif_priv *osif_priv;

	if (filter->found_vdev)
		return;

	wlan_vdev_obj_lock(vdev);

	osif_priv = wlan_vdev_get_ospriv(vdev);
	if (!osif_priv) {
		wlan_vdev_obj_unlock(vdev);
		return;
	}

	if (!osif_priv->wdev) {
		wlan_vdev_obj_unlock(vdev);
		return;
	}

	if (!qdf_str_cmp(osif_priv->wdev->netdev->name, filter->ifname))
		filter->found_vdev = vdev;

	wlan_vdev_obj_unlock(vdev);
}

/**
 * os_if_get_ndi_vdev_by_ifname() - function to return vdev object from psoc
 * matching given interface name
 * @psoc: psoc object
 * @ifname: interface name
 *
 * This function returns vdev object from psoc by interface name. If found this
 * will also take reference with given ref_id
 *
 * Return : vdev object if found, NULL otherwise
 */
static struct wlan_objmgr_vdev *
os_if_get_ndi_vdev_by_ifname(struct wlan_objmgr_psoc *psoc, const char *ifname)
{
	QDF_STATUS status;
	struct ndi_find_vdev_filter filter = {0};

	filter.ifname = ifname;
	wlan_objmgr_iterate_obj_list(psoc, WLAN_VDEV_OP,
				     os_if_get_ndi_vdev_by_ifname_cb,
				     &filter, 0, WLAN_NAN_ID);

	if (!filter.found_vdev)
		return NULL;

	status = wlan_objmgr_vdev_try_get_ref(filter.found_vdev, WLAN_NAN_ID);
	if (QDF_IS_STATUS_ERROR(status))
		return NULL;

	return filter.found_vdev;
}

/**
 * os_if_ndi_get_if_name() - get vdev's interface name
 * @vdev: VDEV object
 *
 * API to get vdev's interface name
 *
 * Return: vdev's interface name
 */
static const uint8_t *os_if_ndi_get_if_name(struct wlan_objmgr_vdev *vdev)
{
	struct vdev_osif_priv *osif_priv;

	wlan_vdev_obj_lock(vdev);

	osif_priv = wlan_vdev_get_ospriv(vdev);
	if (!osif_priv) {
		wlan_vdev_obj_unlock(vdev);
		return NULL;
	}

	if (!osif_priv->wdev) {
		wlan_vdev_obj_unlock(vdev);
		return NULL;
	}

	wlan_vdev_obj_unlock(vdev);

	return osif_priv->wdev->netdev->name;
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(5, 12, 0) || \
(defined CFG80211_CHANGE_NETDEV_REGISTRATION_SEMANTICS))
static int os_if_nan_ndi_open(struct wlan_objmgr_psoc *psoc,
			      const char *iface_name)
{
	return 0;
}
#else
static int os_if_nan_ndi_open(struct wlan_objmgr_psoc *psoc,
			      const char *iface_name)
{
	QDF_STATUS status;
	struct nan_callbacks cb_obj;
	int ret;

	status = ucfg_nan_get_callbacks(psoc, &cb_obj);
	if (QDF_IS_STATUS_ERROR(status)) {
		osif_err("Couldn't get callback object");
		return -EINVAL;
	}

	ret = cb_obj.ndi_open(iface_name, false);
	if (ret)
		osif_err("ndi_open failed");

	return ret;
}
#endif

static int __os_if_nan_process_ndi_create(struct wlan_objmgr_psoc *psoc,
					  const char *iface_name,
					  struct nlattr **tb)
{
	int ret;
	QDF_STATUS status;
	uint16_t transaction_id;
	struct wlan_objmgr_vdev *nan_vdev;
	struct nan_callbacks cb_obj;

	osif_debug("enter");

	nan_vdev = os_if_get_ndi_vdev_by_ifname(psoc, iface_name);
	if (nan_vdev) {
		osif_err("NAN data interface %s is already present",
			 iface_name);
		wlan_objmgr_vdev_release_ref(nan_vdev, WLAN_NAN_ID);
		return -EEXIST;
	}

	if (!tb[QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID]) {
		osif_err("transaction id is unavailable");
		return -EINVAL;
	}
	transaction_id =
		nla_get_u16(tb[QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID]);

	status = ucfg_nan_get_callbacks(psoc, &cb_obj);
	if (QDF_IS_STATUS_ERROR(status)) {
		osif_err("Couldn't get callback object");
		return -EINVAL;
	}

	if (cb_obj.ndi_set_mode(iface_name)) {
		osif_err("NDI set mode fails");
		return -EINVAL;
	}

	ret = os_if_nan_ndi_open(psoc, iface_name);
	if (ret)
		return ret;

	return cb_obj.ndi_start(iface_name, transaction_id);
}

static int
osif_nla_str(struct nlattr **tb, size_t attr_id, const char **out_str)
{
	if (!tb || !tb[attr_id])
		return -EINVAL;

	*out_str = nla_data(tb[attr_id]);

	return 0;
}

static int osif_net_dev_from_vdev(struct wlan_objmgr_vdev *vdev,
				  struct net_device **out_net_dev)
{
	struct vdev_osif_priv *priv;

	if (!vdev)
		return -EINVAL;

	priv = wlan_vdev_get_ospriv(vdev);
	if (!priv || !priv->wdev || !priv->wdev->netdev)
		return -EINVAL;

	*out_net_dev = priv->wdev->netdev;

	return 0;
}

static int osif_net_dev_from_ifname(struct wlan_objmgr_psoc *psoc,
				    const char *iface_name,
				    struct net_device **out_net_dev)
{
	struct wlan_objmgr_vdev *vdev;
	struct net_device *net_dev;
	int errno;

	vdev = os_if_get_ndi_vdev_by_ifname(psoc, iface_name);
	if (!vdev)
		return -EINVAL;

	errno = osif_net_dev_from_vdev(vdev, &net_dev);

	wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);

	if (errno)
		return errno;

	*out_net_dev = net_dev;

	return 0;
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(5, 12, 0) || \
(defined CFG80211_CHANGE_NETDEV_REGISTRATION_SEMANTICS))
static int os_if_nan_process_ndi_create(struct wlan_objmgr_psoc *psoc,
					struct nlattr **tb,
					struct wireless_dev *wdev)
{
	struct osif_vdev_sync *vdev_sync;
	const char *ifname;
	int errno;

	osif_debug("enter");

	errno = osif_nla_str(tb, QCA_WLAN_VENDOR_ATTR_NDP_IFACE_STR, &ifname);
	if (errno)
		goto err;

	errno = osif_vdev_sync_trans_start(wdev->netdev, &vdev_sync);
	if (errno)
		goto err;

	errno = __os_if_nan_process_ndi_create(psoc, ifname, tb);
	if (errno) {
		osif_vdev_sync_trans_stop(vdev_sync);
		goto err;
	}

	osif_vdev_sync_trans_stop(vdev_sync);

	return 0;
err:
	return errno;
}
#else

static int
osif_device_from_psoc(struct wlan_objmgr_psoc *psoc, struct device **out_dev)
{
	qdf_device_t qdf_dev;

	if (!psoc)
		return -EINVAL;

	qdf_dev = wlan_psoc_get_qdf_dev(psoc);
	if (!qdf_dev || !qdf_dev->dev)
		return -EINVAL;

	*out_dev = qdf_dev->dev;

	return 0;
}

static int os_if_nan_process_ndi_create(struct wlan_objmgr_psoc *psoc,
					struct nlattr **tb,
					struct wireless_dev *wdev)
{
	struct device *dev;
	struct net_device *net_dev;
	struct osif_vdev_sync *vdev_sync;
	const char *ifname;
	int errno;

	osif_debug("enter");

	errno = osif_nla_str(tb, QCA_WLAN_VENDOR_ATTR_NDP_IFACE_STR, &ifname);
	if (errno)
		return errno;

	errno = osif_device_from_psoc(psoc, &dev);
	if (errno)
		return errno;

	errno = osif_vdev_sync_create_and_trans(dev, &vdev_sync);
	if (errno)
		return errno;

	errno = __os_if_nan_process_ndi_create(psoc, ifname, tb);
	if (errno)
		goto destroy_sync;

	errno = osif_net_dev_from_ifname(psoc, ifname, &net_dev);
	if (errno)
		goto destroy_sync;

	osif_vdev_sync_register(net_dev, wdev, vdev_sync);
	osif_vdev_sync_trans_stop(vdev_sync);

	return 0;

destroy_sync:
	osif_vdev_sync_trans_stop(vdev_sync);
	osif_vdev_sync_destroy(vdev_sync);

	return errno;
}
#endif

static int __os_if_nan_process_ndi_delete(struct wlan_objmgr_psoc *psoc,
					  const char *iface_name,
					  struct nlattr **tb)
{
	uint8_t vdev_id;
	QDF_STATUS status;
	uint32_t num_peers;
	uint16_t transaction_id;
	struct nan_callbacks cb_obj;
	struct wlan_objmgr_vdev *nan_vdev = NULL;

	if (!tb[QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID]) {
		osif_err("Transaction id is unavailable");
		return -EINVAL;
	}

	nan_vdev = os_if_get_ndi_vdev_by_ifname(psoc, iface_name);
	if (!nan_vdev) {
		osif_debug("Nan datapath interface is not present");
		return -EINVAL;
	}

	transaction_id =
		nla_get_u16(tb[QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID]);
	vdev_id = wlan_vdev_get_id(nan_vdev);
	num_peers = ucfg_nan_get_active_peers(nan_vdev);
	/*
	 * os_if_get_ndi_vdev_by_ifname increments ref count
	 * decrement here since vdev returned by that api is not used any more
	 */
	wlan_objmgr_vdev_release_ref(nan_vdev, WLAN_NAN_ID);

	/* check if there are active peers on the adapter */
	if (num_peers)
		osif_err("NDP peers active: %d, active NDPs may not be terminated",
			 num_peers);

	status = ucfg_nan_get_callbacks(psoc, &cb_obj);
	if (QDF_IS_STATUS_ERROR(status)) {
		osif_err("Couldn't get ballback object");
		return -EINVAL;
	}

	return cb_obj.ndi_delete(vdev_id, iface_name, transaction_id);
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(5, 12, 0) || \
(defined CFG80211_CHANGE_NETDEV_REGISTRATION_SEMANTICS))
static int os_if_nan_process_ndi_delete(struct wlan_objmgr_psoc *psoc,
					struct nlattr **tb)
{
	struct net_device *net_dev;
	struct osif_vdev_sync *vdev_sync;
	const char *ifname;
	int errno;

	osif_debug("enter");

	errno = osif_nla_str(tb, QCA_WLAN_VENDOR_ATTR_NDP_IFACE_STR, &ifname);
	if (errno)
		return errno;

	errno = osif_net_dev_from_ifname(psoc, ifname, &net_dev);
	if (errno)
		return errno;

	errno = osif_vdev_sync_trans_start_wait(net_dev, &vdev_sync);
	if (errno)
		return errno;

	errno = __os_if_nan_process_ndi_delete(psoc, ifname, tb);
	if (errno)
		goto reregister;

	osif_vdev_sync_trans_stop(vdev_sync);

	return 0;

reregister:
	osif_vdev_sync_trans_stop(vdev_sync);

	return errno;
}
#else
static int os_if_nan_process_ndi_delete(struct wlan_objmgr_psoc *psoc,
					struct nlattr **tb)
{
	struct net_device *net_dev;
	struct osif_vdev_sync *vdev_sync;
	const char *ifname;
	int errno;

	osif_debug("enter");

	errno = osif_nla_str(tb, QCA_WLAN_VENDOR_ATTR_NDP_IFACE_STR, &ifname);
	if (errno)
		return errno;

	errno = osif_net_dev_from_ifname(psoc, ifname, &net_dev);
	if (errno)
		return errno;

	errno = osif_vdev_sync_trans_start_wait(net_dev, &vdev_sync);
	if (errno)
		return errno;

	osif_vdev_sync_unregister(net_dev);
	osif_vdev_sync_wait_for_ops(vdev_sync);

	errno = __os_if_nan_process_ndi_delete(psoc, ifname, tb);
	if (errno)
		goto reregister;

	osif_vdev_sync_trans_stop(vdev_sync);
	osif_vdev_sync_destroy(vdev_sync);

	return 0;

reregister:
	osif_vdev_sync_register(net_dev, wdev, vdev_sync);
	osif_vdev_sync_trans_stop(vdev_sync);

	return errno;
}
#endif

/**
 * os_if_nan_parse_security_params() - parse vendor attributes for security
 * params.
 * @tb: parsed NL attribute list
 * @ncs_sk_type: out parameter to populate ncs_sk_type
 * @pmk: out parameter to populate pmk
 * @passphrase: out parameter to populate passphrase
 * @service_name: out parameter to populate service_name
 * @ndp_add_param: parameters to populate csid and gtk
 *
 * Return:  0 on success or error code on failure
 */
static int os_if_nan_parse_security_params(struct nlattr **tb,
			uint32_t *ncs_sk_type, struct nan_datapath_pmk *pmk,
			struct ndp_passphrase *passphrase,
			struct ndp_service_name *service_name,
			struct ndp_additional_params *ndp_add_param)
{
	struct nlattr *attr;

	if (!ncs_sk_type || !pmk || !passphrase || !service_name) {
		osif_err("out buffers for one or more parameters is null");
		return -EINVAL;
	}

	if (tb[QCA_WLAN_VENDOR_ATTR_NDP_CSID]) {
		*ncs_sk_type =
			nla_get_u32(tb[QCA_WLAN_VENDOR_ATTR_NDP_CSID]);
	}

	if (tb[QCA_WLAN_VENDOR_ATTR_NDP_PMK]) {
		pmk->pmk_len = nla_len(tb[QCA_WLAN_VENDOR_ATTR_NDP_PMK]);
		qdf_mem_copy(pmk->pmk,
			     nla_data(tb[QCA_WLAN_VENDOR_ATTR_NDP_PMK]),
			     pmk->pmk_len);
		osif_err("pmk len: %d", pmk->pmk_len);
		QDF_TRACE_HEX_DUMP(QDF_MODULE_ID_HDD, QDF_TRACE_LEVEL_ERROR,
				   pmk->pmk, pmk->pmk_len);
	}

	if (tb[QCA_WLAN_VENDOR_ATTR_NDP_PASSPHRASE]) {
		passphrase->passphrase_len =
			nla_len(tb[QCA_WLAN_VENDOR_ATTR_NDP_PASSPHRASE]);
		qdf_mem_copy(passphrase->passphrase,
			     nla_data(tb[QCA_WLAN_VENDOR_ATTR_NDP_PASSPHRASE]),
			     passphrase->passphrase_len);
		osif_err("passphrase len: %d", passphrase->passphrase_len);
		QDF_TRACE_HEX_DUMP(QDF_MODULE_ID_HDD, QDF_TRACE_LEVEL_ERROR,
				   passphrase->passphrase,
				   passphrase->passphrase_len);
	}

	if (tb[QCA_WLAN_VENDOR_ATTR_NDP_SERVICE_NAME]) {
		service_name->service_name_len =
			nla_len(tb[QCA_WLAN_VENDOR_ATTR_NDP_SERVICE_NAME]);
		qdf_mem_copy(service_name->service_name,
			     nla_data(
				     tb[QCA_WLAN_VENDOR_ATTR_NDP_SERVICE_NAME]),
			     service_name->service_name_len);
		osif_err("service_name len: %d",
			 service_name->service_name_len);
		QDF_TRACE_HEX_DUMP(QDF_MODULE_ID_HDD, QDF_TRACE_LEVEL_ERROR,
				   service_name->service_name,
				   service_name->service_name_len);
	}

	attr = tb[QCA_WLAN_VENDOR_ATTR_NDP_CSIA_CAPABILITIES];
	if (attr)
		ndp_add_param->csid_cap = nla_get_u8(attr);

	ndp_add_param->gtk =
			nla_get_flag(tb[QCA_WLAN_VENDOR_ATTR_NDP_GTK_REQUIRED]);

	return 0;
}

/**
 * __os_if_nan_process_ndp_initiator_req() - NDP initiator request handler
 * @psoc: psoc object
 * @iface_name: interface name
 * @tb: parsed NL attribute list
 *
 * tb will contain following vendor attributes:
 * QCA_WLAN_VENDOR_ATTR_NDP_IFACE_STR
 * QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID
 * QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL - optional
 * QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL_CONFIG
 * QCA_WLAN_VENDOR_ATTR_NDP_SERVICE_INSTANCE_ID
 * QCA_WLAN_VENDOR_ATTR_NDP_PEER_DISCOVERY_MAC_ADDR
 * QCA_WLAN_VENDOR_ATTR_NDP_APP_INFO - optional
 * QCA_WLAN_VENDOR_ATTR_NDP_CONFIG_QOS - optional
 * QCA_WLAN_VENDOR_ATTR_NDP_PMK - optional
 * QCA_WLAN_VENDOR_ATTR_NDP_CSID - optional
 * QCA_WLAN_VENDOR_ATTR_NDP_PASSPHRASE - optional
 * QCA_WLAN_VENDOR_ATTR_NDP_SERVICE_NAME - optional
 *
 * Return:  0 on success or error code on failure
 */
static int __os_if_nan_process_ndp_initiator_req(struct wlan_objmgr_psoc *psoc,
						 const char *iface_name,
						 struct nlattr **tb)
{
	int ret = 0;
	QDF_STATUS status;
	enum nan_datapath_state state;
	struct wlan_objmgr_vdev *nan_vdev;
	struct nan_datapath_initiator_req req = {0};

	nan_vdev = os_if_get_ndi_vdev_by_ifname(psoc, iface_name);
	if (!nan_vdev) {
		osif_err("NAN data interface %s not available", iface_name);
		return -EINVAL;
	}

	if (nan_vdev->vdev_mlme.vdev_opmode != QDF_NDI_MODE) {
		osif_err("Interface found is not NDI");
		ret = -EINVAL;
		goto initiator_req_failed;
	}

	state = ucfg_nan_get_ndi_state(nan_vdev);
	if (state == NAN_DATA_NDI_DELETED_STATE ||
	    state == NAN_DATA_NDI_DELETING_STATE ||
	    state == NAN_DATA_NDI_CREATING_STATE) {
		osif_err("Data request not allowed in NDI current state: %d",
			 state);
		ret = -EINVAL;
		goto initiator_req_failed;
	}

	if (!ucfg_nan_is_sta_ndp_concurrency_allowed(psoc, nan_vdev)) {
		osif_err("NDP creation not allowed");
		ret = -EOPNOTSUPP;
		goto initiator_req_failed;
	}

	if (!tb[QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID]) {
		osif_err("Transaction ID is unavailable");
		ret = -EINVAL;
		goto initiator_req_failed;
	}
	req.transaction_id =
		nla_get_u16(tb[QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID]);

	if (tb[QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL]) {
		req.channel = nla_get_u32(tb[QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL]);

		if (tb[QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL_CONFIG]) {
			req.channel_cfg = nla_get_u32(
				tb[QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL_CONFIG]);
		} else {
			osif_err("Channel config is unavailable");
			ret = -EINVAL;
			goto initiator_req_failed;
		}
	}

	if (!tb[QCA_WLAN_VENDOR_ATTR_NDP_SERVICE_INSTANCE_ID]) {
		osif_err("NDP service instance ID is unavailable");
		ret = -EINVAL;
		goto initiator_req_failed;
	}
	req.service_instance_id =
		nla_get_u32(tb[QCA_WLAN_VENDOR_ATTR_NDP_SERVICE_INSTANCE_ID]);

	qdf_mem_copy(req.self_ndi_mac_addr.bytes,
		     wlan_vdev_mlme_get_macaddr(nan_vdev), QDF_MAC_ADDR_SIZE);

	if (!tb[QCA_WLAN_VENDOR_ATTR_NDP_PEER_DISCOVERY_MAC_ADDR]) {
		osif_err("NDI peer discovery mac addr is unavailable");
		ret = -EINVAL;
		goto initiator_req_failed;
	}
	qdf_mem_copy(req.peer_discovery_mac_addr.bytes,
		     nla_data(
			  tb[QCA_WLAN_VENDOR_ATTR_NDP_PEER_DISCOVERY_MAC_ADDR]),
		     QDF_MAC_ADDR_SIZE);

	if (tb[QCA_WLAN_VENDOR_ATTR_NDP_APP_INFO]) {
		req.ndp_info.ndp_app_info_len =
			nla_len(tb[QCA_WLAN_VENDOR_ATTR_NDP_APP_INFO]);
		qdf_mem_copy(req.ndp_info.ndp_app_info,
			     nla_data(tb[QCA_WLAN_VENDOR_ATTR_NDP_APP_INFO]),
			     req.ndp_info.ndp_app_info_len);
	}

	if (tb[QCA_WLAN_VENDOR_ATTR_NDP_CONFIG_QOS]) {
		/* at present ndp config stores 4 bytes QOS info only */
		req.ndp_config.ndp_cfg_len = 4;
		*((uint32_t *)req.ndp_config.ndp_cfg) =
			nla_get_u32(tb[QCA_WLAN_VENDOR_ATTR_NDP_CONFIG_QOS]);
	}

	if (tb[QCA_WLAN_VENDOR_ATTR_NDP_IPV6_ADDR]) {
		req.is_ipv6_addr_present = true;
		qdf_mem_copy(req.ipv6_addr,
			     nla_data(tb[QCA_WLAN_VENDOR_ATTR_NDP_IPV6_ADDR]),
			     QDF_IPV6_ADDR_SIZE);
	}

	if (os_if_nan_parse_security_params(tb, &req.ncs_sk_type, &req.pmk,
					    &req.passphrase,
					    &req.service_name,
					    &req.ndp_add_params)) {
		osif_err("inconsistent security params in request.");
		ret = -EINVAL;
		goto initiator_req_failed;
	}

	req.vdev = nan_vdev;

	os_if_cstats_log_ndp_initiator_req_evt(&req);

	status = ucfg_nan_req_processor(nan_vdev, &req, NDP_INITIATOR_REQ);
	ret = qdf_status_to_os_return(status);
initiator_req_failed:
	if (ret)
		wlan_objmgr_vdev_release_ref(nan_vdev, WLAN_NAN_ID);

	return ret;
}

static int os_if_nan_process_ndp_initiator_req(struct wlan_objmgr_psoc *psoc,
					       struct nlattr **tb)
{
	struct net_device *net_dev;
	struct osif_vdev_sync *vdev_sync;
	const char *ifname;
	int errno;

	errno = osif_nla_str(tb, QCA_WLAN_VENDOR_ATTR_NDP_IFACE_STR, &ifname);
	if (errno)
		return errno;

	errno = osif_net_dev_from_ifname(psoc, ifname, &net_dev);
	if (errno)
		return errno;

	errno = osif_vdev_sync_op_start(net_dev, &vdev_sync);
	if (errno)
		return errno;

	errno = __os_if_nan_process_ndp_initiator_req(psoc, ifname, tb);

	osif_vdev_sync_op_stop(vdev_sync);

	return errno;
}

/**
 * __os_if_nan_process_ndp_responder_req() - NDP responder request handler
 * @psoc: psoc object
 * @tb: parsed NL attribute list
 *
 * tb includes following vendor attributes:
 * QCA_WLAN_VENDOR_ATTR_NDP_IFACE_STR
 * QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID
 * QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID
 * QCA_WLAN_VENDOR_ATTR_NDP_RESPONSE_CODE
 * QCA_WLAN_VENDOR_ATTR_NDP_APP_INFO - optional
 * QCA_WLAN_VENDOR_ATTR_NDP_CONFIG_QOS - optional
 * QCA_WLAN_VENDOR_ATTR_NDP_PMK - optional
 * QCA_WLAN_VENDOR_ATTR_NDP_CSID - optional
 * QCA_WLAN_VENDOR_ATTR_NDP_PASSPHRASE - optional
 * QCA_WLAN_VENDOR_ATTR_NDP_SERVICE_NAME - optional
 *
 * Return: 0 on success or error code on failure
 */
static int __os_if_nan_process_ndp_responder_req(struct wlan_objmgr_psoc *psoc,
						 struct nlattr **tb)
{
	int ret = 0;
	QDF_STATUS status;
	enum nan_datapath_state state;
	struct wlan_objmgr_vdev *nan_vdev = NULL;
	struct nan_datapath_responder_req req = {0};
	const char *iface_name;
	int errno;

	if (!tb[QCA_WLAN_VENDOR_ATTR_NDP_RESPONSE_CODE]) {
		osif_err("ndp_rsp is unavailable");
		return -EINVAL;
	}
	req.ndp_rsp = nla_get_u32(tb[QCA_WLAN_VENDOR_ATTR_NDP_RESPONSE_CODE]);

	if (req.ndp_rsp == NAN_DATAPATH_RESPONSE_ACCEPT) {
		errno = osif_nla_str(tb, QCA_WLAN_VENDOR_ATTR_NDP_IFACE_STR,
				     &iface_name);

		if (errno) {
			osif_err("NAN data iface not provided");
			return errno;
		}
		/* Check for an existing NAN interface */
		nan_vdev = os_if_get_ndi_vdev_by_ifname(psoc, iface_name);
		if (!nan_vdev) {
			osif_err("NAN data iface %s not available",
				 iface_name);
			return -ENODEV;
		}

		if (nan_vdev->vdev_mlme.vdev_opmode != QDF_NDI_MODE) {
			osif_err("Interface found is not NDI");
			ret = -ENODEV;
			goto responder_req_failed;
		}

		if (!ucfg_nan_is_sta_ndp_concurrency_allowed(psoc, nan_vdev)) {
			osif_err("NDP creation not allowed");
			ret = -EOPNOTSUPP;
			goto responder_req_failed;
		}
	} else {
		/*
		 * If the data indication is rejected, the userspace
		 * may not send the iface name. Use the first NDI
		 * in that case
		 */
		osif_debug("ndp rsp rejected, using first NDI");

		nan_vdev = wlan_objmgr_get_vdev_by_opmode_from_psoc(
				psoc, QDF_NDI_MODE, WLAN_NAN_ID);
		if (!nan_vdev) {
			osif_err("NAN data iface is not available");
			return -ENODEV;
		}
	}

	state = ucfg_nan_get_ndi_state(nan_vdev);
	if (state == NAN_DATA_NDI_DELETED_STATE ||
	    state == NAN_DATA_NDI_DELETING_STATE ||
	    state == NAN_DATA_NDI_CREATING_STATE) {
		osif_err("Data request not allowed in current NDI state:%d",
			 state);
		ret = -EAGAIN;
		goto responder_req_failed;
	}

	if (!tb[QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID]) {
		osif_err("Transaction ID is unavailable");
		ret = -EINVAL;
		goto responder_req_failed;
	}
	req.transaction_id =
		nla_get_u16(tb[QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID]);

	if (!tb[QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID]) {
		osif_err("Instance ID is unavailable");
		ret = -EINVAL;
		goto responder_req_failed;
	}
	req.ndp_instance_id =
		nla_get_u32(tb[QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID]);

	if (tb[QCA_WLAN_VENDOR_ATTR_NDP_APP_INFO]) {
		req.ndp_info.ndp_app_info_len =
			nla_len(tb[QCA_WLAN_VENDOR_ATTR_NDP_APP_INFO]);
		qdf_mem_copy(req.ndp_info.ndp_app_info,
			     nla_data(tb[QCA_WLAN_VENDOR_ATTR_NDP_APP_INFO]),
			     req.ndp_info.ndp_app_info_len);
	} else {
		osif_debug("NDP app info is unavailable");
	}

	if (tb[QCA_WLAN_VENDOR_ATTR_NDP_CONFIG_QOS]) {
		/* at present ndp config stores 4 bytes QOS info only */
		req.ndp_config.ndp_cfg_len = 4;
		*((uint32_t *)req.ndp_config.ndp_cfg) =
			nla_get_u32(tb[QCA_WLAN_VENDOR_ATTR_NDP_CONFIG_QOS]);
	} else {
		osif_debug("NDP config data is unavailable");
	}

	if (tb[QCA_WLAN_VENDOR_ATTR_NDP_IPV6_ADDR]) {
		req.is_ipv6_addr_present = true;
		qdf_mem_copy(req.ipv6_addr,
			     nla_data(tb[QCA_WLAN_VENDOR_ATTR_NDP_IPV6_ADDR]),
			     QDF_IPV6_ADDR_SIZE);
	}
	if (tb[QCA_WLAN_VENDOR_ATTR_NDP_TRANSPORT_PORT]) {
		req.is_port_present = true;
		req.port = nla_get_u16(
			tb[QCA_WLAN_VENDOR_ATTR_NDP_TRANSPORT_PORT]);
	}
	if (tb[QCA_WLAN_VENDOR_ATTR_NDP_TRANSPORT_PROTOCOL]) {
		req.is_protocol_present = true;
		req.protocol = nla_get_u8(
			tb[QCA_WLAN_VENDOR_ATTR_NDP_TRANSPORT_PROTOCOL]);
	}
	osif_debug("ipv6 addr present: %d, addr: %pI6",
		   req.is_ipv6_addr_present, req.ipv6_addr);
	osif_debug("port %d,  present: %d protocol %d,  present: %d",
		   req.port, req.is_port_present, req.protocol,
		   req.is_protocol_present);

	if (os_if_nan_parse_security_params(tb, &req.ncs_sk_type, &req.pmk,
					    &req.passphrase, &req.service_name,
					    &req.ndp_add_params)) {
		osif_err("inconsistent security params in request.");
		ret = -EINVAL;
		goto responder_req_failed;
	}

	os_if_cstats_log_ndp_responder_req_evt(nan_vdev, &req);

	osif_debug("vdev_id: %d, transaction_id: %d, ndp_rsp %d, ndp_instance_id: %d, ndp_app_info_len: %d, csid: %d",
		   wlan_vdev_get_id(nan_vdev), req.transaction_id, req.ndp_rsp,
		   req.ndp_instance_id, req.ndp_info.ndp_app_info_len,
		   req.ncs_sk_type);

	req.vdev = nan_vdev;
	status = ucfg_nan_req_processor(nan_vdev, &req, NDP_RESPONDER_REQ);
	ret = qdf_status_to_os_return(status);

responder_req_failed:
	if (ret)
		wlan_objmgr_vdev_release_ref(nan_vdev, WLAN_NAN_ID);

	return ret;

}

static int os_if_nan_process_ndp_responder_req(struct wlan_objmgr_psoc *psoc,
					       struct nlattr **tb,
					       struct wireless_dev *wdev)
{
	struct osif_vdev_sync *vdev_sync;
	int errno;

	errno = osif_vdev_sync_op_start(wdev->netdev, &vdev_sync);
	if (errno)
		return errno;

	errno = __os_if_nan_process_ndp_responder_req(psoc, tb);

	osif_vdev_sync_op_stop(vdev_sync);

	return errno;
}

/**
 * __os_if_nan_process_ndp_end_req() - NDP end request handler
 * @psoc: pointer to psoc object
 *
 * @tb: parsed NL attribute list
 * tb includes following vendor attributes:
 * QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID
 *
 * Return: 0 on success or error code on failure
 */
static int __os_if_nan_process_ndp_end_req(struct wlan_objmgr_psoc *psoc,
					   struct nlattr **tb)
{
	int ret = 0;
	QDF_STATUS status;
	struct wlan_objmgr_vdev *nan_vdev;
	struct nan_datapath_end_req req = {0};

	if (!tb[QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID]) {
		osif_err("Transaction ID is unavailable");
		return -EINVAL;
	}
	req.transaction_id =
		nla_get_u16(tb[QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID]);

	if (!tb[QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID_ARRAY]) {
		osif_err("NDP instance ID array is unavailable");
		return -EINVAL;
	}

	req.num_ndp_instances =
		nla_len(tb[QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID_ARRAY]) /
			sizeof(uint32_t);
	if (0 >= req.num_ndp_instances) {
		osif_err("Num NDP instances is 0");
		return -EINVAL;
	}
	qdf_mem_copy(req.ndp_ids,
		     nla_data(tb[QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID_ARRAY]),
		     req.num_ndp_instances * sizeof(uint32_t));

	osif_debug("sending ndp_end_req to SME, transaction_id: %d",
		   req.transaction_id);

	nan_vdev = wlan_objmgr_get_vdev_by_opmode_from_psoc(psoc, QDF_NDI_MODE,
							    WLAN_NAN_ID);
	if (!nan_vdev) {
		osif_err("NAN data interface is not available");
		return -EINVAL;
	}

	req.vdev = nan_vdev;

	os_if_cstats_log_ndp_end_req_evt(nan_vdev, &req);

	status = ucfg_nan_req_processor(nan_vdev, &req, NDP_END_REQ);
	ret = qdf_status_to_os_return(status);
	if (ret)
		wlan_objmgr_vdev_release_ref(nan_vdev, WLAN_NAN_ID);

	return ret;
}

static int os_if_nan_process_ndp_end_req(struct wlan_objmgr_psoc *psoc,
					 struct nlattr **tb)
{
	struct wlan_objmgr_vdev *vdev;
	struct net_device *net_dev;
	struct osif_vdev_sync *vdev_sync;
	int errno;

	vdev = wlan_objmgr_get_vdev_by_opmode_from_psoc(psoc, QDF_NDI_MODE,
							WLAN_NAN_ID);
	if (!vdev)
		return -EINVAL;

	errno = osif_net_dev_from_vdev(vdev, &net_dev);

	wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);

	if (errno)
		return errno;

	errno = osif_vdev_sync_op_start(net_dev, &vdev_sync);
	if (errno)
		return errno;

	errno = __os_if_nan_process_ndp_end_req(psoc, tb);

	osif_vdev_sync_op_stop(vdev_sync);

	return errno;
}

static int __os_if_nan_process_ndp_update_config(struct wlan_objmgr_psoc *psoc,
						 struct nlattr **tb)
{
	int ret = 0;
	QDF_STATUS status;
	struct wlan_objmgr_vdev *ndi_vdev;
	struct nan_datapath_update_config config = {0};

	if (!tb[QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID]) {
		osif_err("Instance ID is unavailable");
		return -EINVAL;
	}
	config.ndp_instance_id =
		nla_get_u32(tb[QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID]);

	if (!tb[QCA_WLAN_VENDOR_ATTR_NDP_MAX_LATENCY_MS] &&
	    !tb[QCA_WLAN_VENDOR_ATTR_NDP_TPUT]) {
		osif_err("Max latency and throughput are unavailable");
		return -EINVAL;
	}
	if (tb[QCA_WLAN_VENDOR_ATTR_NDP_MAX_LATENCY_MS])
		config.latency_ms =
		nla_get_u32(tb[QCA_WLAN_VENDOR_ATTR_NDP_MAX_LATENCY_MS]);
	if (tb[QCA_WLAN_VENDOR_ATTR_NDP_TPUT])
		config.tput_mbps =
			nla_get_u32(tb[QCA_WLAN_VENDOR_ATTR_NDP_TPUT]);

	ndi_vdev = wlan_objmgr_get_vdev_by_opmode_from_psoc(psoc, QDF_NDI_MODE,
							    WLAN_NAN_ID);
	if (!ndi_vdev) {
		osif_err("NAN data interface is not available");
		return -EINVAL;
	}

	config.vdev = ndi_vdev;

	status = ucfg_nan_req_processor(ndi_vdev, &config, NDP_UPDATE_CONFIG);
	ret = qdf_status_to_os_return(status);

	if (ret)
		wlan_objmgr_vdev_release_ref(ndi_vdev, WLAN_NAN_ID);
	return ret;
}

static int os_if_nan_process_ndp_update_config(struct wlan_objmgr_psoc *psoc,
					       struct nlattr **tb)
{
	struct wlan_objmgr_vdev *vdev;
	struct net_device *net_dev;
	struct osif_vdev_sync *vdev_sync;
	int errno;

	vdev = wlan_objmgr_get_vdev_by_opmode_from_psoc(psoc, QDF_NDI_MODE,
							WLAN_NAN_ID);
	if (!vdev)
		return -EINVAL;

	errno = osif_net_dev_from_vdev(vdev, &net_dev);

	wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);

	if (errno)
		return errno;

	errno = osif_vdev_sync_op_start(net_dev, &vdev_sync);
	if (errno)
		return errno;

	errno = __os_if_nan_process_ndp_update_config(psoc, tb);

	osif_vdev_sync_op_stop(vdev_sync);

	return errno;
}

int os_if_nan_process_ndp_cmd(struct wlan_objmgr_psoc *psoc,
			      const void *data, int data_len,
			      bool is_ndp_allowed,
			      struct wireless_dev *wdev)
{
	uint32_t ndp_cmd_type;
	uint16_t transaction_id;
	struct nlattr *tb[QCA_WLAN_VENDOR_ATTR_NDP_PARAMS_MAX + 1];
	char *iface_name;

	if (wlan_cfg80211_nla_parse(tb, QCA_WLAN_VENDOR_ATTR_NDP_PARAMS_MAX,
				    data, data_len, vendor_attr_policy)) {
		osif_err("Invalid NDP vendor command attributes");
		return -EINVAL;
	}

	/* Parse and fetch NDP Command Type*/
	if (!tb[QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD]) {
		osif_err("NAN datapath cmd type failed");
		return -EINVAL;
	}
	ndp_cmd_type = nla_get_u32(tb[QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD]);

	if (!tb[QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID]) {
		osif_err("attr transaction id failed");
		return -EINVAL;
	}
	transaction_id = nla_get_u16(
			tb[QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID]);

	if (tb[QCA_WLAN_VENDOR_ATTR_NDP_IFACE_STR]) {
		iface_name = nla_data(tb[QCA_WLAN_VENDOR_ATTR_NDP_IFACE_STR]);
		osif_debug("Transaction Id: %u NDPCmd: %u iface_name: %s",
			   transaction_id, ndp_cmd_type, iface_name);
	} else {
		osif_debug("Transaction Id: %u NDPCmd: %u iface_name: unspecified",
			   transaction_id, ndp_cmd_type);
	}

	switch (ndp_cmd_type) {
	case QCA_WLAN_VENDOR_ATTR_NDP_INTERFACE_CREATE:
		/**
		 * NDI creation is not allowed if NAN discovery is not running.
		 * Allowing NDI creation when NAN discovery is not enabled may
		 * lead to issues if NDI has to be started in a
		 * 2GHz channel and if the target is not operating in DBS mode.
		 */
		if ((ucfg_is_nan_conc_control_supported(psoc)) &&
		    (!ucfg_is_nan_disc_active(psoc))) {
			osif_err("NDI creation is not allowed when NAN discovery is not running");
			return -EOPNOTSUPP;
		}
		return os_if_nan_process_ndi_create(psoc, tb, wdev);
	case QCA_WLAN_VENDOR_ATTR_NDP_INTERFACE_DELETE:
		return os_if_nan_process_ndi_delete(psoc, tb);
	case QCA_WLAN_VENDOR_ATTR_NDP_INITIATOR_REQUEST:
		if (!is_ndp_allowed) {
			osif_err("Unsupported concurrency for NAN datapath");
			return -EOPNOTSUPP;
		}
		return os_if_nan_process_ndp_initiator_req(psoc, tb);
	case QCA_WLAN_VENDOR_ATTR_NDP_RESPONDER_REQUEST:
		if (!is_ndp_allowed) {
			osif_err("Unsupported concurrency for NAN datapath");
			return -EOPNOTSUPP;
		}
		return os_if_nan_process_ndp_responder_req(psoc, tb, wdev);
	case QCA_WLAN_VENDOR_ATTR_NDP_END_REQUEST:
		if (!is_ndp_allowed) {
			osif_err("Unsupported concurrency for NAN datapath");
			return -EOPNOTSUPP;
		}
		return os_if_nan_process_ndp_end_req(psoc, tb);
	case QCA_WLAN_VENDOR_NDP_SUB_CMD_UPDATE_CONFIG:
		return os_if_nan_process_ndp_update_config(psoc, tb);
	default:
		osif_err("Unrecognized NDP vendor cmd %d", ndp_cmd_type);
		return -EINVAL;
	}

	return -EINVAL;
}

static inline uint32_t osif_ndp_get_ndp_initiator_rsp_len(void)
{
	uint32_t data_len = NLMSG_HDRLEN;

	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_DRV_RESPONSE_STATUS_TYPE].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_DRV_RETURN_VALUE].len);

	return data_len;
}

/**
 * os_if_ndp_initiator_rsp_handler() - NDP initiator response handler
 * @vdev: pointer to vdev object
 * @rsp: response parameters
 *
 * Following vendor event is sent to cfg80211:
 * QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD =
 *         QCA_WLAN_VENDOR_ATTR_NDP_INITIATOR_RESPONSE (4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID (2 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID (4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_DRV_RESPONSE_STATUS_TYPE (4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_DRV_RETURN_VALUE (4 bytes)
 *
 * Return: none
 */
static void os_if_ndp_initiator_rsp_handler(struct wlan_objmgr_vdev *vdev,
					struct nan_datapath_initiator_rsp *rsp)
{
	uint32_t data_len;
	struct sk_buff *vendor_event;
	struct wlan_objmgr_pdev *pdev = wlan_vdev_get_pdev(vdev);
	struct pdev_osif_priv *os_priv = wlan_pdev_get_ospriv(pdev);
	enum qca_nl80211_vendor_subcmds_index index =
		QCA_NL80211_VENDOR_SUBCMD_NDP_INDEX;

	if (!rsp) {
		osif_err("Invalid NDP Initiator response");
		return;
	}

	data_len = osif_ndp_get_ndp_initiator_rsp_len();
	vendor_event = wlan_cfg80211_vendor_event_alloc(os_priv->wiphy, NULL,
							data_len, index,
							GFP_ATOMIC);
	if (!vendor_event) {
		osif_err("wlan_cfg80211_vendor_event_alloc failed");
		return;
	}

	if (nla_put_u32(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD,
			QCA_WLAN_VENDOR_ATTR_NDP_INITIATOR_RESPONSE))
		goto ndp_initiator_rsp_nla_failed;

	if (nla_put_u16(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID,
			rsp->transaction_id))
		goto ndp_initiator_rsp_nla_failed;

	if (nla_put_u32(vendor_event,
			QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID,
			rsp->ndp_instance_id))
		goto ndp_initiator_rsp_nla_failed;

	if (nla_put_u32(vendor_event,
			QCA_WLAN_VENDOR_ATTR_NDP_DRV_RESPONSE_STATUS_TYPE,
			rsp->status))
		goto ndp_initiator_rsp_nla_failed;

	if (nla_put_u32(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_DRV_RETURN_VALUE,
			rsp->reason))
		goto ndp_initiator_rsp_nla_failed;

	os_if_cstats_log_ndp_initiator_resp_evt(vdev, rsp);

	osif_debug("NDP Initiator rsp sent, tid:%d, instance id:%d, status:%d, reason: %d",
		   rsp->transaction_id, rsp->ndp_instance_id, rsp->status,
		   rsp->reason);
	wlan_cfg80211_vendor_event(vendor_event, GFP_ATOMIC);
	return;
ndp_initiator_rsp_nla_failed:
	osif_err("nla_put api failed");
	wlan_cfg80211_vendor_free_skb(vendor_event);
}

static inline uint32_t osif_ndp_get_ndp_responder_rsp_len(void)
{
	uint32_t data_len = NLMSG_HDRLEN;

	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_DRV_RESPONSE_STATUS_TYPE].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_DRV_RETURN_VALUE].len);

	return data_len;
}

/*
 * os_if_ndp_responder_rsp_handler() - NDP responder response handler
 * @vdev: pointer to vdev object
 * @rsp: response parameters
 *
 * Following vendor event is sent to cfg80211:
 * QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD =
 *         QCA_WLAN_VENDOR_ATTR_NDP_RESPONDER_RESPONSE (4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID (2 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_DRV_RESPONSE_STATUS_TYPE (4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_DRV_RETURN_VALUE (4 bytes)
 *
 * Return: none
 */
static void os_if_ndp_responder_rsp_handler(struct wlan_objmgr_vdev *vdev,
				      struct nan_datapath_responder_rsp *rsp)
{
	uint16_t data_len;
	struct sk_buff *vendor_event;
	struct wlan_objmgr_pdev *pdev = wlan_vdev_get_pdev(vdev);
	struct pdev_osif_priv *os_priv = wlan_pdev_get_ospriv(pdev);
	enum qca_nl80211_vendor_subcmds_index index =
		QCA_NL80211_VENDOR_SUBCMD_NDP_INDEX;

	if (!rsp) {
		osif_err("Invalid NDP Responder response");
		return;
	}

	data_len = osif_ndp_get_ndp_responder_rsp_len();
	vendor_event = wlan_cfg80211_vendor_event_alloc(os_priv->wiphy, NULL,
							data_len, index,
							GFP_ATOMIC);
	if (!vendor_event) {
		osif_err("wlan_cfg80211_vendor_event_alloc failed");
		return;
	}

	if (nla_put_u32(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD,
	   QCA_WLAN_VENDOR_ATTR_NDP_RESPONDER_RESPONSE))
		goto ndp_responder_rsp_nla_failed;

	if (nla_put_u16(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID,
	   rsp->transaction_id))
		goto ndp_responder_rsp_nla_failed;

	if (nla_put_u32(vendor_event,
			QCA_WLAN_VENDOR_ATTR_NDP_DRV_RESPONSE_STATUS_TYPE,
	   rsp->status))
		goto ndp_responder_rsp_nla_failed;

	if (nla_put_u32(vendor_event,
	   QCA_WLAN_VENDOR_ATTR_NDP_DRV_RETURN_VALUE,
	   rsp->reason))
		goto ndp_responder_rsp_nla_failed;

	os_if_cstats_log_ndp_responder_resp_evt(vdev, rsp);

	wlan_cfg80211_vendor_event(vendor_event, GFP_ATOMIC);
	return;
ndp_responder_rsp_nla_failed:
	osif_err("nla_put api failed");
	wlan_cfg80211_vendor_free_skb(vendor_event);
}

static inline uint32_t osif_ndp_get_ndp_req_ind_len(
				struct nan_datapath_indication_event *event)
{
	uint32_t data_len = NLMSG_HDRLEN;

	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_SERVICE_INSTANCE_ID].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_CONFIG_QOS].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_CSID].len);
	/* allocate space including NULL terminator */
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_IFACE_STR].len + 1);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_NDI_MAC_ADDR].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_PEER_DISCOVERY_MAC_ADDR].len);
	if (event->is_ipv6_addr_present)
		data_len += nla_total_size(vendor_attr_policy[
				QCA_WLAN_VENDOR_ATTR_NDP_IPV6_ADDR].len);
	if (event->scid.scid_len)
		data_len += nla_total_size(event->scid.scid_len);
	if (event->ndp_info.ndp_app_info_len)
		data_len += nla_total_size(event->ndp_info.ndp_app_info_len);
	if (event->is_service_id_present)
		data_len += nla_total_size(vendor_attr_policy[
				QCA_WLAN_VENDOR_ATTR_NDP_SERVICE_ID].len);

	if (event->ndp_add_params.csid_cap)
		data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_CSIA_CAPABILITIES].len);
	if (event->ndp_add_params.gtk)
		data_len += nla_total_size(vendor_attr_policy[
				QCA_WLAN_VENDOR_ATTR_NDP_GTK_REQUIRED].len);

	return data_len;
}

/**
 * os_if_ndp_indication_handler() - NDP indication handler
 * @vdev: pointer to vdev object
 * @event: indication parameters
 *
 * Following vendor event is sent to cfg80211:
 * QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD =
 *         QCA_WLAN_VENDOR_ATTR_NDP_REQUEST_IND (4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_IFACE_STR (IFNAMSIZ)
 * QCA_WLAN_VENDOR_ATTR_NDP_SERVICE_INSTANCE_ID (4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_NDI_MAC_ADDR (6 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_PEER_DISCOVERY_MAC_ADDR (6 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID (4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_APP_INFO (ndp_app_info_len size)
 * QCA_WLAN_VENDOR_ATTR_NDP_CONFIG_QOS (4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_CSID(4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_SCID(scid_len in size)
 * QCA_WLAN_VENDOR_ATTR_NDP_IPV6_ADDR (16 bytes)
 *
 * Return: none
 */
static void os_if_ndp_indication_handler(struct wlan_objmgr_vdev *vdev,
				struct nan_datapath_indication_event *event)
{
	const uint8_t *ifname;
	uint16_t data_len;
	qdf_size_t ifname_len;
	uint32_t ndp_qos_config;
	struct sk_buff *vendor_event;
	enum nan_datapath_state state;
	struct wlan_objmgr_pdev *pdev = wlan_vdev_get_pdev(vdev);
	struct pdev_osif_priv *os_priv = wlan_pdev_get_ospriv(pdev);
	enum qca_nl80211_vendor_subcmds_index index =
		QCA_NL80211_VENDOR_SUBCMD_NDP_INDEX;

	if (!event) {
		osif_err("Invalid NDP Indication");
		return;
	}

	osif_debug("NDP Indication, policy: %d", event->policy);
	state = ucfg_nan_get_ndi_state(vdev);
	/* check if we are in middle of deleting/creating the interface */

	if (state == NAN_DATA_NDI_DELETED_STATE ||
	    state == NAN_DATA_NDI_DELETING_STATE ||
	    state == NAN_DATA_NDI_CREATING_STATE) {
		osif_err("Data request not allowed in current NDI state: %d",
			 state);
		return;
	}

	ifname = os_if_ndi_get_if_name(vdev);
	if (!ifname) {
		osif_err("ifname is null");
		return;
	}
	ifname_len = qdf_str_len(ifname);
	if (ifname_len > IFNAMSIZ) {
		osif_err("ifname(%zu) too long", ifname_len);
		return;
	}

	data_len = osif_ndp_get_ndp_req_ind_len(event);
	/* notify response to the upper layer */
	vendor_event = wlan_cfg80211_vendor_event_alloc(os_priv->wiphy,
							NULL, data_len,
							index, GFP_ATOMIC);
	if (!vendor_event) {
		osif_err("wlan_cfg80211_vendor_event_alloc failed");
		return;
	}

	if (nla_put_u32(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD,
			QCA_WLAN_VENDOR_ATTR_NDP_REQUEST_IND))
		goto ndp_indication_nla_failed;

	if (nla_put(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_IFACE_STR,
		    ifname_len, ifname))
		goto ndp_indication_nla_failed;

	if (nla_put_u32(vendor_event,
			QCA_WLAN_VENDOR_ATTR_NDP_SERVICE_INSTANCE_ID,
			event->service_instance_id))
		goto ndp_indication_nla_failed;

	if (nla_put(vendor_event,
		    QCA_WLAN_VENDOR_ATTR_NDP_NDI_MAC_ADDR,
		    QDF_MAC_ADDR_SIZE, event->peer_mac_addr.bytes))
		goto ndp_indication_nla_failed;

	if (nla_put(vendor_event,
		    QCA_WLAN_VENDOR_ATTR_NDP_PEER_DISCOVERY_MAC_ADDR,
		    QDF_MAC_ADDR_SIZE, event->peer_discovery_mac_addr.bytes))
		goto ndp_indication_nla_failed;

	if (nla_put_u32(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID,
			event->ndp_instance_id))
		goto ndp_indication_nla_failed;

	if (event->ndp_info.ndp_app_info_len)
		if (nla_put(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_APP_INFO,
			    event->ndp_info.ndp_app_info_len,
			    event->ndp_info.ndp_app_info))
			goto ndp_indication_nla_failed;

	if (event->ndp_config.ndp_cfg_len) {
		ndp_qos_config = *((uint32_t *)event->ndp_config.ndp_cfg);
		/* at present ndp config stores 4 bytes QOS info only */
		if (nla_put_u32(vendor_event,
				QCA_WLAN_VENDOR_ATTR_NDP_CONFIG_QOS,
				ndp_qos_config))
			goto ndp_indication_nla_failed;
	}

	if (event->scid.scid_len) {
		if (nla_put_u32(vendor_event,
				QCA_WLAN_VENDOR_ATTR_NDP_CSID,
				event->ncs_sk_type))
			goto ndp_indication_nla_failed;

		if (nla_put(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_SCID,
			    event->scid.scid_len,
			    event->scid.scid))
			goto ndp_indication_nla_failed;

		osif_debug("csid: %d, scid_len: %d",
			   event->ncs_sk_type, event->scid.scid_len);

		QDF_TRACE_HEX_DUMP(QDF_MODULE_ID_HDD, QDF_TRACE_LEVEL_DEBUG,
				   event->scid.scid, event->scid.scid_len);
	}

	if (event->is_ipv6_addr_present) {
		if (nla_put(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_IPV6_ADDR,
			    QDF_IPV6_ADDR_SIZE, event->ipv6_addr))
			goto ndp_indication_nla_failed;
	}

	if (event->is_service_id_present) {
		if (nla_put(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_SERVICE_ID,
			    NDP_SERVICE_ID_LEN, event->service_id))
			goto ndp_indication_nla_failed;
	}

	if (event->ndp_add_params.csid_cap) {
		if (nla_put_u8(vendor_event,
			       QCA_WLAN_VENDOR_ATTR_NDP_CSIA_CAPABILITIES,
			       event->ndp_add_params.csid_cap))
			goto ndp_indication_nla_failed;
	}

	if (event->ndp_add_params.gtk) {
		if (nla_put_flag(vendor_event,
				 QCA_WLAN_VENDOR_ATTR_NDP_GTK_REQUIRED))
			goto ndp_indication_nla_failed;
	}

	os_if_cstats_log_ndp_indication_evt(vdev, event);

	wlan_cfg80211_vendor_event(vendor_event, GFP_ATOMIC);
	return;
ndp_indication_nla_failed:
	osif_err("nla_put api failed");
	wlan_cfg80211_vendor_free_skb(vendor_event);
}

static inline uint32_t osif_ndp_get_ndp_confirm_ind_len(
				struct nan_datapath_confirm_event *ndp_confirm)
{
	uint32_t ch_info_len = 0;
	uint32_t data_len = NLMSG_HDRLEN;

	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_NDI_MAC_ADDR].len);
	/* allocate space including NULL terminator */
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_IFACE_STR].len + 1);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_RESPONSE_CODE].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_DRV_RETURN_VALUE].len);
	if (ndp_confirm->ndp_info.ndp_app_info_len)
		data_len +=
			nla_total_size(ndp_confirm->ndp_info.ndp_app_info_len);

	if (ndp_confirm->is_ipv6_addr_present)
		data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_IPV6_ADDR].len);
	if (ndp_confirm->is_port_present)
		data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_TRANSPORT_PORT].len);
	if (ndp_confirm->is_protocol_present)
		data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_TRANSPORT_PROTOCOL].len);

	/* ch_info is a nested array of following attributes */
	ch_info_len += nla_total_size(
		vendor_attr_policy[QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL].len);
	ch_info_len += nla_total_size(
		vendor_attr_policy[QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL_WIDTH].len);
	ch_info_len += nla_total_size(
		vendor_attr_policy[QCA_WLAN_VENDOR_ATTR_NDP_NSS].len);

	if (ndp_confirm->num_channels)
		data_len += ndp_confirm->num_channels *
				nla_total_size(ch_info_len);

	return data_len;
}

static QDF_STATUS os_if_ndp_confirm_pack_ch_info(struct sk_buff *event,
				struct nan_datapath_confirm_event *ndp_confirm)
{
	int idx = 0;
	struct nlattr *ch_array, *ch_element;

	if (!ndp_confirm->num_channels)
		return QDF_STATUS_SUCCESS;

	ch_array = nla_nest_start(event, QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL_INFO);
	if (!ch_array)
		return QDF_STATUS_E_FAULT;

	for (idx = 0; idx < ndp_confirm->num_channels; idx++) {
		ch_element = nla_nest_start(event, idx);
		if (!ch_element)
			return QDF_STATUS_E_FAULT;

		if (nla_put_u32(event, QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL,
				ndp_confirm->ch[idx].freq))
			return QDF_STATUS_E_FAULT;

		if (nla_put_u32(event, QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL_WIDTH,
				ndp_confirm->ch[idx].ch_width))
			return QDF_STATUS_E_FAULT;

		if (nla_put_u32(event, QCA_WLAN_VENDOR_ATTR_NDP_NSS,
				ndp_confirm->ch[idx].nss))
			return QDF_STATUS_E_FAULT;
		nla_nest_end(event, ch_element);
	}
	nla_nest_end(event, ch_array);

	return QDF_STATUS_SUCCESS;
}

#ifdef NDP_TX_BW_FLOW_CTRL
static void os_if_ndp_update_peer_bw(struct wlan_objmgr_vdev *vdev,
				     struct qdf_mac_addr *peer_mac,
				     struct nan_datapath_channel_info *ch,
				     uint32_t num_channels)
{
	struct wlan_objmgr_psoc *psoc = wlan_vdev_get_psoc(vdev);
	uint8_t vdev_id = wlan_vdev_get_id(vdev);
	struct nan_callbacks cb_obj;
	enum phy_ch_width max_peer_bw;
	QDF_STATUS status;
	uint32_t i;

	if (!num_channels)
		return;

	status = ucfg_nan_get_callbacks(psoc, &cb_obj);
	if (QDF_IS_STATUS_ERROR(status)) {
		osif_err("Failed to get NAN callbacks");
		return;
	}

	max_peer_bw = ch[0].ch_width;
	for (i = 1; i < num_channels; i++) {
		if (ch[i].ch_width > max_peer_bw)
			max_peer_bw = ch[i].ch_width;
	}

	if (cb_obj.ndp_update_peer_bw)
		cb_obj.ndp_update_peer_bw(vdev_id, peer_mac, max_peer_bw);
}
#else
static inline
void os_if_ndp_update_peer_bw(struct wlan_objmgr_vdev *vdev,
			      struct qdf_mac_addr *peer_mac,
			      struct nan_datapath_channel_info *ch,
			      uint32_t num_channels)
{
}
#endif

/**
 * os_if_ndp_confirm_ind_handler() - NDP confirm indication handler
 * @vdev: pointer to vdev object
 * @ndp_confirm: indication parameters
 *
 * Following vendor event is sent to cfg80211:
 * QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD =
 *         QCA_WLAN_VENDOR_ATTR_NDP_CONFIRM_IND (4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID (4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_NDI_MAC_ADDR (6 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_IFACE_STR (IFNAMSIZ)
 * QCA_WLAN_VENDOR_ATTR_NDP_APP_INFO (ndp_app_info_len size)
 * QCA_WLAN_VENDOR_ATTR_NDP_RESPONSE_CODE (4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_DRV_RETURN_VALUE (4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_IPV6_ADDR (16 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_TRANSPORT_PORT (2 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_TRANSPORT_PROTOCOL (1 byte)
 *
 * Return: none
 */
static void
os_if_ndp_confirm_ind_handler(struct wlan_objmgr_vdev *vdev,
			      struct nan_datapath_confirm_event *ndp_confirm)
{
	const uint8_t *ifname;
	uint32_t data_len;
	QDF_STATUS status;
	qdf_size_t ifname_len;
	struct sk_buff *vendor_event;
	struct wlan_objmgr_pdev *pdev = wlan_vdev_get_pdev(vdev);
	struct pdev_osif_priv *os_priv = wlan_pdev_get_ospriv(pdev);
	enum qca_nl80211_vendor_subcmds_index index =
		QCA_NL80211_VENDOR_SUBCMD_NDP_INDEX;

	if (!ndp_confirm) {
		osif_err("Invalid NDP Initiator response");
		return;
	}

	os_if_ndp_update_peer_bw(vdev, &ndp_confirm->peer_ndi_mac_addr,
				 ndp_confirm->ch, ndp_confirm->num_channels);

	ifname = os_if_ndi_get_if_name(vdev);
	if (!ifname) {
		osif_err("ifname is null");
		return;
	}
	ifname_len = qdf_str_len(ifname);
	if (ifname_len > IFNAMSIZ) {
		osif_err("ifname(%zu) too long", ifname_len);
		return;
	}

	data_len = osif_ndp_get_ndp_confirm_ind_len(ndp_confirm);
	vendor_event = wlan_cfg80211_vendor_event_alloc(os_priv->wiphy, NULL,
							data_len, index,
							GFP_ATOMIC);
	if (!vendor_event) {
		osif_err("wlan_cfg80211_vendor_event_alloc failed");
		return;
	}

	if (nla_put_u32(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD,
			QCA_WLAN_VENDOR_ATTR_NDP_CONFIRM_IND))
		goto ndp_confirm_nla_failed;

	if (nla_put_u32(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID,
			ndp_confirm->ndp_instance_id))
		goto ndp_confirm_nla_failed;

	if (nla_put(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_NDI_MAC_ADDR,
		    QDF_MAC_ADDR_SIZE, ndp_confirm->peer_ndi_mac_addr.bytes))
		goto ndp_confirm_nla_failed;

	if (nla_put(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_IFACE_STR,
		    ifname_len, ifname))
		goto ndp_confirm_nla_failed;

	if (ndp_confirm->ndp_info.ndp_app_info_len &&
		nla_put(vendor_event,
			QCA_WLAN_VENDOR_ATTR_NDP_APP_INFO,
			ndp_confirm->ndp_info.ndp_app_info_len,
			ndp_confirm->ndp_info.ndp_app_info))
		goto ndp_confirm_nla_failed;

	if (nla_put_u32(vendor_event,
			QCA_WLAN_VENDOR_ATTR_NDP_RESPONSE_CODE,
			ndp_confirm->rsp_code))
		goto ndp_confirm_nla_failed;

	if (nla_put_u32(vendor_event,
			QCA_WLAN_VENDOR_ATTR_NDP_DRV_RETURN_VALUE,
			ndp_confirm->reason_code))
		goto ndp_confirm_nla_failed;

	if (nla_put_u32(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_NUM_CHANNELS,
			ndp_confirm->num_channels))
		goto ndp_confirm_nla_failed;

	status = os_if_ndp_confirm_pack_ch_info(vendor_event, ndp_confirm);
	if (QDF_IS_STATUS_ERROR(status))
		goto ndp_confirm_nla_failed;

	if (ndp_confirm->is_ipv6_addr_present) {
		if (nla_put(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_IPV6_ADDR,
			    QDF_IPV6_ADDR_SIZE, ndp_confirm->ipv6_addr))
			goto ndp_confirm_nla_failed;
	}
	if (ndp_confirm->is_port_present)
		if (nla_put_u16(vendor_event,
				QCA_WLAN_VENDOR_ATTR_NDP_TRANSPORT_PORT,
				ndp_confirm->port))
			goto ndp_confirm_nla_failed;
	if (ndp_confirm->is_protocol_present)
		if (nla_put_u8(vendor_event,
			       QCA_WLAN_VENDOR_ATTR_NDP_TRANSPORT_PROTOCOL,
			       ndp_confirm->protocol))
			goto ndp_confirm_nla_failed;

	wlan_cfg80211_vendor_event(vendor_event, GFP_ATOMIC);

	os_if_cstats_log_ndp_confirm_evt(vdev, ndp_confirm);

	osif_debug("NDP confirm sent, ndp instance id: %d, peer addr: "QDF_MAC_ADDR_FMT" rsp_code: %d, reason_code: %d",
		   ndp_confirm->ndp_instance_id,
		   QDF_MAC_ADDR_REF(ndp_confirm->peer_ndi_mac_addr.bytes),
		   ndp_confirm->rsp_code, ndp_confirm->reason_code);

	return;
ndp_confirm_nla_failed:
	osif_err("nla_put api failed");
	wlan_cfg80211_vendor_free_skb(vendor_event);
}

static inline uint32_t osif_ndp_get_ndp_end_rsp_len(void)
{
	uint32_t data_len = NLMSG_HDRLEN;

	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_DRV_RESPONSE_STATUS_TYPE].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_DRV_RETURN_VALUE].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID].len);

	return data_len;
}

/**
 * os_if_ndp_end_rsp_handler() - NDP end response handler
 * @vdev: pointer to vdev object
 * @rsp: response parameters
 *
 * Following vendor event is sent to cfg80211:
 * QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD =
 *         QCA_WLAN_VENDOR_ATTR_NDP_END_RESPONSE(4 bytest)
 * QCA_WLAN_VENDOR_ATTR_NDP_DRV_RESPONSE_STATUS_TYPE (4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_DRV_RETURN_VALUE (4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID (2 bytes)
 *
 * Return: none
 */
static void os_if_ndp_end_rsp_handler(struct wlan_objmgr_vdev *vdev,
				struct nan_datapath_end_rsp_event *rsp)
{
	uint32_t data_len;
	struct sk_buff *vendor_event;
	struct wlan_objmgr_pdev *pdev = wlan_vdev_get_pdev(vdev);
	struct pdev_osif_priv *os_priv = wlan_pdev_get_ospriv(pdev);
	enum qca_nl80211_vendor_subcmds_index index =
		QCA_NL80211_VENDOR_SUBCMD_NDP_INDEX;

	if (!rsp) {
		osif_err("Invalid ndp end response");
		return;
	}

	data_len = osif_ndp_get_ndp_end_rsp_len();
	vendor_event = wlan_cfg80211_vendor_event_alloc(os_priv->wiphy, NULL,
							data_len, index,
							GFP_ATOMIC);
	if (!vendor_event) {
		osif_err("wlan_cfg80211_vendor_event_alloc failed");
		return;
	}

	if (nla_put_u32(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD,
			QCA_WLAN_VENDOR_ATTR_NDP_END_RESPONSE))
		goto ndp_end_rsp_nla_failed;

	if (nla_put_u32(vendor_event,
			QCA_WLAN_VENDOR_ATTR_NDP_DRV_RESPONSE_STATUS_TYPE,
			rsp->status))
		goto ndp_end_rsp_nla_failed;

	if (nla_put_u32(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_DRV_RETURN_VALUE,
			rsp->reason))
		goto ndp_end_rsp_nla_failed;

	if (nla_put_u16(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID,
			rsp->transaction_id))
		goto ndp_end_rsp_nla_failed;

	os_if_cstats_log_ndp_end_rsp_evt(vdev, rsp);

	osif_debug("NDP End rsp sent, transaction id: %u, status: %u, reason: %u",
		   rsp->transaction_id, rsp->status, rsp->reason);
	wlan_cfg80211_vendor_event(vendor_event, GFP_ATOMIC);
	return;

ndp_end_rsp_nla_failed:
	osif_err("nla_put api failed");
	wlan_cfg80211_vendor_free_skb(vendor_event);
}

static inline uint32_t osif_ndp_get_ndp_end_ind_len(
			struct nan_datapath_end_indication_event *end_ind)
{
	uint32_t data_len = NLMSG_HDRLEN;

	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD].len);
	if (end_ind->num_ndp_ids)
		data_len += nla_total_size(end_ind->num_ndp_ids *
							sizeof(uint32_t));

	return data_len;
}

/**
 * os_if_ndp_end_ind_handler() - NDP end indication handler
 * @vdev: pointer to vdev object
 * @end_ind: indication parameters
 *
 * Following vendor event is sent to cfg80211:
 * QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD =
 *         QCA_WLAN_VENDOR_ATTR_NDP_END_IND (4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID_ARRAY (4 * num of NDP Instances)
 *
 * Return: none
 */
static void os_if_ndp_end_ind_handler(struct wlan_objmgr_vdev *vdev,
			struct nan_datapath_end_indication_event *end_ind)
{
	uint32_t data_len, i;
	uint32_t *ndp_instance_array;
	struct sk_buff *vendor_event;
	struct wlan_objmgr_pdev *pdev = wlan_vdev_get_pdev(vdev);
	struct pdev_osif_priv *os_priv = wlan_pdev_get_ospriv(pdev);
	enum qca_nl80211_vendor_subcmds_index index =
		QCA_NL80211_VENDOR_SUBCMD_NDP_INDEX;

	if (!end_ind) {
		osif_err("Invalid ndp end indication");
		return;
	}

	ndp_instance_array = qdf_mem_malloc(end_ind->num_ndp_ids *
		sizeof(*ndp_instance_array));
	if (!ndp_instance_array)
		return;

	for (i = 0; i < end_ind->num_ndp_ids; i++)
		ndp_instance_array[i] = end_ind->ndp_map[i].ndp_instance_id;

	data_len = osif_ndp_get_ndp_end_ind_len(end_ind);
	vendor_event = wlan_cfg80211_vendor_event_alloc(os_priv->wiphy, NULL,
							data_len, index,
							GFP_ATOMIC);
	if (!vendor_event) {
		qdf_mem_free(ndp_instance_array);
		osif_err("wlan_cfg80211_vendor_event_alloc failed");
		return;
	}

	if (nla_put_u32(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD,
			QCA_WLAN_VENDOR_ATTR_NDP_END_IND))
		goto ndp_end_ind_nla_failed;

	if (nla_put(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID_ARRAY,
			end_ind->num_ndp_ids * sizeof(*ndp_instance_array),
			ndp_instance_array))
		goto ndp_end_ind_nla_failed;

	wlan_cfg80211_vendor_event(vendor_event, GFP_ATOMIC);
	qdf_mem_free(ndp_instance_array);
	return;

ndp_end_ind_nla_failed:
	osif_err("nla_put api failed");
	wlan_cfg80211_vendor_free_skb(vendor_event);
	qdf_mem_free(ndp_instance_array);
}

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
/**
 * os_if_nan_ndi_peer_create_rsp_signal() - Signal completion of a pending
 * NDI peer create request
 * @vdev: vdev object on which the new NDP peer was indicated
 *
 * This function signals completion of the waiting thread in
 * os_if_nan_ndi_peer_create() once firmware indicates the NDI peer has
 * actually been created.
 *
 * Return: none
 */
static void os_if_nan_ndi_peer_create_rsp_signal(struct wlan_objmgr_vdev *vdev)
{
	struct wlan_objmgr_psoc *psoc;
	struct osif_request *request;

	psoc = wlan_vdev_get_psoc(vdev);
	if (!psoc) {
		osif_err("psoc is NULL");
		return;
	}

	request = osif_request_get(nan_get_ndp_peer_create_ctx(psoc));
	if (!request) {
		osif_debug("Obsolete request");
		return;
	}

	osif_request_complete(request);
	osif_request_put(request);
}
#else
static inline void
os_if_nan_ndi_peer_create_rsp_signal(struct wlan_objmgr_vdev *vdev)
{
}
#endif /* WLAN_FEATURE_NAN && FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE */

/**
 * os_if_new_peer_ind_handler() - NDP new peer indication handler
 * @vdev: vdev object
 * @peer_ind: indication parameters
 *
 * Return: none
 */
static void os_if_new_peer_ind_handler(struct wlan_objmgr_vdev *vdev,
			struct nan_datapath_peer_ind *peer_ind)
{
	int ret;
	QDF_STATUS status;
	uint8_t vdev_id = wlan_vdev_get_id(vdev);
	struct wlan_objmgr_psoc *psoc = wlan_vdev_get_psoc(vdev);
	uint32_t active_peers = ucfg_nan_get_active_peers(vdev);
	struct nan_callbacks cb_obj;

	if (!peer_ind) {
		osif_err("Invalid new NDP peer params");
		return;
	}

	status = ucfg_nan_get_callbacks(psoc, &cb_obj);
	if (QDF_IS_STATUS_ERROR(status)) {
		osif_err("failed to get callbacks");
		return;
	}

	os_if_cstats_log_ndp_new_peer_evt(vdev, peer_ind);

	osif_debug("vdev_id: %d, peer_mac: "QDF_MAC_ADDR_FMT,
		   vdev_id, QDF_MAC_ADDR_REF(peer_ind->peer_mac_addr.bytes));
	ret = cb_obj.new_peer_ind(vdev_id, peer_ind->sta_id,
				&peer_ind->peer_mac_addr,
				(active_peers == 0 ? true : false));
	if (ret) {
		osif_err("new peer handling at HDD failed %d", ret);
		return;
	}

	active_peers++;
	ucfg_nan_set_active_peers(vdev, active_peers);
	ucfg_nan_cache_ndp_peer_mac_addr(psoc, &peer_ind->peer_mac_addr);
	osif_debug("num_peers: %d", active_peers);

	os_if_nan_ndi_peer_create_rsp_signal(vdev);
}

/**
 * os_if_ndp_end_all_handler: Handler for NDP_END_ALL request cmd
 * @vdev: pointer to vdev object
 *
 * Return: None
 */
static void os_if_ndp_end_all_handler(struct wlan_objmgr_vdev *vdev)
{
	struct nan_vdev_priv_obj *vdev_nan_obj;
	struct osif_request *request;

	vdev_nan_obj = nan_get_vdev_priv_obj(vdev);
	if (!vdev_nan_obj) {
		osif_err("vdev_nan_obj is NULL");
		return;
	}

	request = osif_request_get(vdev_nan_obj->disable_context);
	if (!request) {
		osif_debug("Obsolete request");
		return;
	}

	osif_request_complete(request);
	osif_request_put(request);
}

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
/**
 * os_if_nan_ndi_peer_delete_rsp_signal() - Signal completion of a pending
 * NDI peer delete request
 * @vdev: vdev object on which the NDP peer departed indication was received
 *
 * This function signals completion of the waiting thread in
 * os_if_nan_process_del_sta() once firmware indicates the NDI peer has
 * actually departed/been deleted.
 *
 * Return: none
 */
static void os_if_nan_ndi_peer_delete_rsp_signal(struct wlan_objmgr_vdev *vdev)
{
	struct wlan_objmgr_psoc *psoc;
	struct nan_psoc_priv_obj *psoc_priv;
	struct osif_request *request;

	psoc = wlan_vdev_get_psoc(vdev);
	if (!psoc) {
		osif_err("psoc is NULL");
		return;
	}

	psoc_priv = nan_get_psoc_priv_obj(psoc);
	if (!psoc_priv) {
		osif_err("psoc_priv is NULL");
		return;
	}

	request = osif_request_get(psoc_priv->ndp_peer_delete_ctx);
	if (!request) {
		osif_debug("Obsolete request");
		return;
	}

	osif_request_complete(request);
	osif_request_put(request);
}
#else
static inline void
os_if_nan_ndi_peer_delete_rsp_signal(struct wlan_objmgr_vdev *vdev)
{
}
#endif /* WLAN_FEATURE_NAN && FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE */

/**
 * os_if_peer_departed_ind_handler() - Handle NDP peer departed indication
 * @vdev: vdev object
 * @peer_ind: indication parameters
 *
 * Return: none
 */
static void os_if_peer_departed_ind_handler(struct wlan_objmgr_vdev *vdev,
			struct nan_datapath_peer_ind *peer_ind)
{
	QDF_STATUS status;
	struct nan_callbacks cb_obj;
	uint8_t vdev_id = wlan_vdev_get_id(vdev);
	struct wlan_objmgr_psoc *psoc = wlan_vdev_get_psoc(vdev);
	uint32_t active_peers = ucfg_nan_get_active_peers(vdev);

	status = ucfg_nan_get_callbacks(psoc, &cb_obj);
	if (QDF_IS_STATUS_ERROR(status)) {
		osif_err("failed to get callbacks");
		return;
	}

	if (!peer_ind) {
		osif_err("Invalid new NDP peer params");
		return;
	}
	osif_debug("vdev_id: %d, peer_mac: "QDF_MAC_ADDR_FMT,
		   vdev_id, QDF_MAC_ADDR_REF(peer_ind->peer_mac_addr.bytes));
	active_peers--;
	ucfg_nan_set_active_peers(vdev, active_peers);
	cb_obj.peer_departed_ind(vdev_id, peer_ind->sta_id,
				&peer_ind->peer_mac_addr,
				(active_peers == 0 ? true : false));

	os_if_nan_ndi_peer_delete_rsp_signal(vdev);

	/* if no peer left, stop wait timer for NDP_END_ALL` */
	if (!active_peers)
		os_if_ndp_end_all_handler(vdev);
}

static inline uint32_t osif_ndp_get_ndi_create_rsp_len(void)
{
	uint32_t data_len = NLMSG_HDRLEN;

	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_DRV_RESPONSE_STATUS_TYPE].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_DRV_RETURN_VALUE].len);

	return data_len;
}

/**
 * os_if_ndp_iface_create_rsp_handler() - NDP iface create response handler
 * @psoc: soc object
 * @vdev: vdev object
 * @rsp_params: response parameters
 *
 * The function is expected to send a response back to the user space
 * even if the creation of BSS has failed
 *
 * Following vendor event is sent to cfg80211:
 * QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD =
 * QCA_WLAN_VENDOR_ATTR_NDP_INTERFACE_CREATE (4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID (2 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_DRV_RESPONSE_STATUS_TYPE (4 bytes)
 * QCA_WLAN_VENDOR_ATTR_NDP_DRV_RETURN_VALUE
 *
 * Return: none
 */
static void os_if_ndp_iface_create_rsp_handler(struct wlan_objmgr_psoc *psoc,
					       struct wlan_objmgr_vdev *vdev,
					       void *rsp_params)
{
	uint32_t data_len;
	QDF_STATUS status;
	bool create_fail = false;
	struct nan_callbacks cb_obj;
	struct sk_buff *vendor_event;
	uint16_t create_transaction_id;
	struct wlan_objmgr_pdev *pdev = wlan_vdev_get_pdev(vdev);
	struct pdev_osif_priv *os_priv = wlan_pdev_get_ospriv(pdev);
	uint32_t create_status = NAN_DATAPATH_RSP_STATUS_ERROR;
	uint32_t create_reason = NAN_DATAPATH_NAN_DATA_IFACE_CREATE_FAILED;
	struct nan_datapath_inf_create_rsp *ndi_rsp =
			(struct nan_datapath_inf_create_rsp *)rsp_params;
	enum qca_nl80211_vendor_subcmds_index index =
		QCA_NL80211_VENDOR_SUBCMD_NDP_INDEX;

	status = ucfg_nan_get_callbacks(psoc, &cb_obj);
	if (QDF_IS_STATUS_ERROR(status)) {
		osif_err("Couldn't get ballback object");
		return;
	}

	if (ndi_rsp) {
		create_status = ndi_rsp->status;
		create_reason = ndi_rsp->reason;
	} else {
		osif_debug("Invalid ndi create response");
		create_fail = true;
	}

	create_transaction_id = ucfg_nan_get_ndp_create_transaction_id(vdev);
	data_len = osif_ndp_get_ndi_create_rsp_len();
	/* notify response to the upper layer */
	vendor_event = wlan_cfg80211_vendor_event_alloc(os_priv->wiphy, NULL,
							data_len, index,
							GFP_KERNEL);
	if (!vendor_event) {
		osif_err("wlan_cfg80211_vendor_event_alloc failed");
		create_fail = true;
		goto close_ndi;
	}

	/* Sub vendor command */
	if (nla_put_u32(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD,
		QCA_WLAN_VENDOR_ATTR_NDP_INTERFACE_CREATE)) {
		osif_err("QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD put fail");
		goto nla_put_failure;
	}

	/* Transaction id */
	if (nla_put_u16(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID,
		create_transaction_id)) {
		osif_err("VENDOR_ATTR_NDP_TRANSACTION_ID put fail");
		goto nla_put_failure;
	}

	/* Status code */
	if (nla_put_u32(vendor_event,
		QCA_WLAN_VENDOR_ATTR_NDP_DRV_RESPONSE_STATUS_TYPE,
		create_status)) {
		osif_err("VENDOR_ATTR_NDP_DRV_RETURN_TYPE put fail");
		goto nla_put_failure;
	}

	/* Status return value */
	if (nla_put_u32(vendor_event,
			QCA_WLAN_VENDOR_ATTR_NDP_DRV_RETURN_VALUE,
			create_reason)) {
		osif_err("VENDOR_ATTR_NDP_DRV_RETURN_VALUE put fail");
		goto nla_put_failure;
	}

	osif_debug("transaction id: %u status code: %u Reason: %u",
		   create_transaction_id, create_status, create_reason);

	if (!create_fail) {
		/* update txrx queues and register self sta */
		cb_obj.drv_ndi_create_rsp_handler(wlan_vdev_get_id(vdev),
						  ndi_rsp);
		wlan_cfg80211_vendor_event(vendor_event, GFP_KERNEL);
	} else {
		osif_err("NDI interface creation failed with reason %d",
			 create_reason);
		wlan_cfg80211_vendor_event(vendor_event, GFP_KERNEL);
		goto close_ndi;
	}

	return;

nla_put_failure:
	wlan_cfg80211_vendor_free_skb(vendor_event);
close_ndi:
	cb_obj.ndi_close(wlan_vdev_get_id(vdev));
	return;
}

/**
 * os_if_ndp_iface_delete_rsp_handler() - NDP iface delete response handler
 * @psoc: soc object
 * @vdev: vdev object
 * @rsp_params: response parameters
 *
 * Return: none
 */
static void os_if_ndp_iface_delete_rsp_handler(struct wlan_objmgr_psoc *psoc,
					      struct wlan_objmgr_vdev *vdev,
					      void *rsp_params)
{
	QDF_STATUS status;
	uint8_t vdev_id = wlan_vdev_get_id(vdev);
	struct nan_datapath_inf_delete_rsp *ndi_rsp = rsp_params;
	struct nan_callbacks cb_obj;

	if (!ndi_rsp) {
		osif_err("Invalid ndi delete response");
		return;
	}

	status = ucfg_nan_get_callbacks(psoc, &cb_obj);
	if (QDF_IS_STATUS_ERROR(status)) {
		osif_err("Couldn't get ballback object");
		return;
	}

	if (ndi_rsp->status == NAN_DATAPATH_RSP_STATUS_SUCCESS)
		osif_debug("NDI BSS successfully stopped");
	else
		osif_debug("NDI BSS stop failed with reason %d",
			   ndi_rsp->reason);

	os_if_cstats_log_ndi_delete_resp_evt(vdev, ndi_rsp);

	ucfg_nan_set_ndi_delete_rsp_reason(vdev, ndi_rsp->reason);
	ucfg_nan_set_ndi_delete_rsp_status(vdev, ndi_rsp->status);
	cb_obj.drv_ndi_delete_rsp_handler(vdev_id);
}

static inline uint32_t osif_ndp_get_ndp_sch_update_ind_len(
			struct nan_datapath_sch_update_event *sch_update)
{
	uint32_t ch_info_len = 0;
	uint32_t data_len = NLMSG_HDRLEN;

	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_PEER_DISCOVERY_MAC_ADDR].len);
	if (sch_update->num_ndp_instances)
		data_len += nla_total_size(sch_update->num_ndp_instances *
					   sizeof(uint32_t));
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_SCHEDULE_UPDATE_REASON].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_NUM_CHANNELS].len);
	/* ch_info is a nested array of following attributes */
	ch_info_len += nla_total_size(
		vendor_attr_policy[QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL].len);
	ch_info_len += nla_total_size(
		vendor_attr_policy[QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL_WIDTH].len);
	ch_info_len += nla_total_size(
		vendor_attr_policy[QCA_WLAN_VENDOR_ATTR_NDP_NSS].len);

	if (sch_update->num_ndp_instances)
		data_len += sch_update->num_ndp_instances *
						nla_total_size(ch_info_len);

	return data_len;
}

static QDF_STATUS os_if_ndp_sch_update_pack_ch_info(struct sk_buff *event,
			struct nan_datapath_sch_update_event *sch_update)
{
	int idx = 0;
	struct nlattr *ch_array, *ch_element;

	osif_debug("num_ch: %d", sch_update->num_channels);
	if (!sch_update->num_channels)
		return QDF_STATUS_SUCCESS;

	ch_array = nla_nest_start(event, QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL_INFO);
	if (!ch_array)
		return QDF_STATUS_E_FAULT;

	for (idx = 0; idx < sch_update->num_channels; idx++) {
		osif_debug("ch[%d]: freq: %d, width: %d, nss: %d",
			   idx, sch_update->ch[idx].freq,
			   sch_update->ch[idx].ch_width,
			   sch_update->ch[idx].nss);
		ch_element = nla_nest_start(event, idx);
		if (!ch_element)
			return QDF_STATUS_E_FAULT;

		if (nla_put_u32(event, QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL,
				sch_update->ch[idx].freq))
			return QDF_STATUS_E_FAULT;

		if (nla_put_u32(event, QCA_WLAN_VENDOR_ATTR_NDP_CHANNEL_WIDTH,
				sch_update->ch[idx].ch_width))
			return QDF_STATUS_E_FAULT;

		if (nla_put_u32(event, QCA_WLAN_VENDOR_ATTR_NDP_NSS,
				sch_update->ch[idx].nss))
			return QDF_STATUS_E_FAULT;
		nla_nest_end(event, ch_element);
	}
	nla_nest_end(event, ch_array);

	return QDF_STATUS_SUCCESS;
}

/**
 * os_if_ndp_sch_update_ind_handler() - NDP schedule update handler
 * @vdev: vdev object pointer
 * @ind: sch update pointer
 *
 * Following vendor event is sent to cfg80211:
 *
 * Return: none
 */
static void os_if_ndp_sch_update_ind_handler(struct wlan_objmgr_vdev *vdev,
					     void *ind)
{
	int idx = 0;
	const uint8_t *ifname;
	QDF_STATUS status;
	uint32_t data_len;
	uint8_t ifname_len;
	struct sk_buff *vendor_event;
	struct nan_datapath_sch_update_event *sch_update = ind;
	struct wlan_objmgr_pdev *pdev = wlan_vdev_get_pdev(vdev);
	struct pdev_osif_priv *os_priv = wlan_pdev_get_ospriv(pdev);
	enum qca_nl80211_vendor_subcmds_index index =
		QCA_NL80211_VENDOR_SUBCMD_NDP_INDEX;
	struct qdf_mac_addr peer_ndi_addr;

	if (!sch_update) {
		osif_err("Invalid sch update params");
		return;
	}

	for (idx = 0; idx < sch_update->num_ndp_instances; idx++) {
		status = ucfg_nan_get_peer_ndi_addr_by_id(vdev,
						 sch_update->ndp_instances[idx],
						 &peer_ndi_addr);
		if (status != QDF_STATUS_SUCCESS)
			continue;

		os_if_ndp_update_peer_bw(vdev, &peer_ndi_addr,
					 sch_update->ch,
					 sch_update->num_channels);
	}

	ifname = os_if_ndi_get_if_name(vdev);
	if (!ifname) {
		osif_err("ifname is null");
		return;
	}
	ifname_len = qdf_str_len(ifname);
	if (ifname_len > IFNAMSIZ) {
		osif_err("ifname(%d) too long", ifname_len);
		return;
	}

	data_len = osif_ndp_get_ndp_sch_update_ind_len(sch_update);
	vendor_event = wlan_cfg80211_vendor_event_alloc(os_priv->wiphy, NULL,
							data_len, index,
							GFP_ATOMIC);
	if (!vendor_event) {
		osif_err("wlan_cfg80211_vendor_event_alloc failed");
		return;
	}

	if (nla_put_u32(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD,
			QCA_WLAN_VENDOR_ATTR_NDP_SCHEDULE_UPDATE_IND))
		goto ndp_sch_ind_nla_failed;

	if (nla_put(vendor_event,
		    QCA_WLAN_VENDOR_ATTR_NDP_PEER_DISCOVERY_MAC_ADDR,
		    QDF_MAC_ADDR_SIZE, sch_update->peer_addr.bytes))
		goto ndp_sch_ind_nla_failed;

	if (nla_put(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_INSTANCE_ID_ARRAY,
		    sch_update->num_ndp_instances * sizeof(uint32_t),
		    sch_update->ndp_instances))
		goto ndp_sch_ind_nla_failed;

	if (nla_put_u32(vendor_event,
			QCA_WLAN_VENDOR_ATTR_NDP_SCHEDULE_UPDATE_REASON,
			sch_update->flags))
		goto ndp_sch_ind_nla_failed;

	if (nla_put_u32(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_NUM_CHANNELS,
			sch_update->num_channels))
		goto ndp_sch_ind_nla_failed;

	status = os_if_ndp_sch_update_pack_ch_info(vendor_event, sch_update);
	if (QDF_IS_STATUS_ERROR(status))
		goto ndp_sch_ind_nla_failed;

	osif_debug("Flags: %d, num_instance_id: %d", sch_update->flags,
		   sch_update->num_ndp_instances);

	for (idx = 0; idx < sch_update->num_ndp_instances; idx++)
		osif_debug("ndp_instance[%d]: %d", idx,
			   sch_update->ndp_instances[idx]);

	wlan_cfg80211_vendor_event(vendor_event, GFP_ATOMIC);
	return;

ndp_sch_ind_nla_failed:
	osif_err("nla_put api failed");
	wlan_cfg80211_vendor_free_skb(vendor_event);
}

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
/**
 * os_if_nan_local_schedule_rsp_handler() - NAN local schedule response handler
 * @vdev: pointer to vdev object
 * @rsp: response parameters
 *
 * This function handles the response from firmware for NAN local schedule
 * configuration request and signals completion to the waiting thread.
 *
 * Return: none
 */
static void
os_if_nan_local_schedule_rsp_handler(struct wlan_objmgr_vdev *vdev,
				     struct nan_local_sched_rsp *rsp)
{
	struct nan_psoc_priv_obj *psoc_priv;
	struct osif_request *request;
	struct wlan_objmgr_psoc *psoc;

	if (!rsp) {
		osif_err("Invalid NAN local schedule response");
		return;
	}

	osif_debug("NAN local schedule response: status=%u, reason=%u",
		   rsp->status, rsp->reason);

	if (rsp->status == NAN_DATAPATH_RSP_STATUS_SUCCESS)
		osif_debug("NAN local schedule configured successfully");
	else
		osif_err("NAN local schedule configuration failed, reason: %u",
			 rsp->reason);

	ucfg_nan_set_local_sched_rsp_status(vdev, rsp->status);

	psoc = wlan_vdev_get_psoc(vdev);
	if (!psoc) {
		osif_err("psoc is NULL");
		return;
	}

	psoc_priv = nan_get_psoc_priv_obj(psoc);
	if (!psoc_priv) {
		osif_err("psoc_priv is NULL");
		return;
	}

	request = osif_request_get(psoc_priv->nan_local_sched_ctx);
	if (!request) {
		osif_debug("Obsolete request");
		return;
	}

	osif_request_complete(request);
	osif_request_put(request);
}

/**
 * os_if_nan_peer_schedule_rsp_handler() - NAN peer schedule response handler
 * @vdev: pointer to vdev object
 * @rsp: response parameters
 *
 * This function handles the response from firmware for NAN peer schedule
 * configuration request and signals completion to the waiting thread.
 *
 * Return: none
 */
static void os_if_nan_peer_schedule_rsp_handler(struct wlan_objmgr_vdev *vdev,
						struct nan_peer_sched_rsp *rsp)
{
	struct nan_psoc_priv_obj *psoc_priv;
	struct osif_request *request;
	struct wlan_objmgr_psoc *psoc;

	if (!rsp) {
		osif_err("Invalid NAN peer schedule response");
		return;
	}

	osif_debug("NAN peer schedule response: status=%u",
		   rsp->status);

	if (rsp->status == NAN_DATAPATH_RSP_STATUS_SUCCESS)
		osif_debug("NAN peer schedule configured successfully");
	else
		osif_err("NAN peer schedule configuration failed, status: %u",
			 rsp->status);

	ucfg_nan_set_peer_sched_rsp_status(vdev, rsp->status);

	psoc = wlan_vdev_get_psoc(vdev);
	if (!psoc) {
		osif_err("psoc is NULL");
		return;
	}

	psoc_priv = nan_get_psoc_priv_obj(psoc);
	if (!psoc_priv) {
		osif_err("psoc_priv is NULL");
		return;
	}

	request = osif_request_get(psoc_priv->nan_peer_sched_ctx);
	if (!request) {
		osif_debug("Obsolete request");
		return;
	}

	osif_request_complete(request);
	osif_request_put(request);
}

/**
 * os_if_nan_peer_params_rsp_handler() - NAN peer params response handler
 * @vdev: pointer to vdev object
 * @rsp: response parameters
 *
 * This function handles the response from firmware for NAN peer params
 * configuration request and signals completion to the waiting thread.
 *
 * Return: none
 */
static void os_if_nan_peer_params_rsp_handler(struct wlan_objmgr_vdev *vdev,
					      struct nan_peer_params_rsp *rsp)
{
	struct nan_psoc_priv_obj *psoc_priv;
	struct osif_request *request;
	struct wlan_objmgr_psoc *psoc;

	if (!rsp) {
		osif_err("Invalid NAN peer params response");
		return;
	}

	osif_debug("NAN peer params response: status=%u", rsp->status);

	if (rsp->status == NAN_DATAPATH_RSP_STATUS_SUCCESS)
		osif_debug("NAN peer params configured successfully");
	else
		osif_err("NAN peer params configuration failed, status: %u",
			 rsp->status);

	ucfg_nan_set_peer_params_rsp_status(vdev, rsp->status);

	psoc = wlan_vdev_get_psoc(vdev);
	if (!psoc) {
		osif_err("psoc is NULL");
		return;
	}

	psoc_priv = nan_get_psoc_priv_obj(psoc);
	if (!psoc_priv) {
		osif_err("psoc_priv is NULL");
		return;
	}

	request = osif_request_get(psoc_priv->nan_peer_params_ctx);
	if (!request) {
		osif_debug("Obsolete request");
		return;
	}

	osif_request_complete(request);
	osif_request_put(request);
}
#else
/**
 * os_if_nan_local_schedule_rsp_handler() - Dummy NAN local schedule
 * response handler
 * @vdev: pointer to vdev object
 * @rsp: response parameters
 *
 * This is a dummy inline function when FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE
 * is not defined.
 *
 * Return: none
 */
static inline void os_if_nan_local_schedule_rsp_handler(
				struct wlan_objmgr_vdev *vdev,
				struct nan_local_sched_rsp *rsp)
{
}

static inline void
os_if_nan_peer_schedule_rsp_handler(struct wlan_objmgr_vdev *vdev,
				    struct nan_peer_sched_rsp *rsp)
{
}

static inline void
os_if_nan_peer_params_rsp_handler(struct wlan_objmgr_vdev *vdev,
				  struct nan_peer_params_rsp *rsp)
{
}
#endif /* WLAN_FEATURE_NAN && FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE */

static void os_if_nan_datapath_event_handler(struct wlan_objmgr_psoc *psoc,
					     struct wlan_objmgr_vdev *vdev,
					     uint32_t type, void *msg)
{
	switch (type) {
	case NAN_DATAPATH_INF_CREATE_RSP:
		os_if_ndp_iface_create_rsp_handler(psoc, vdev, msg);
		break;
	case NAN_DATAPATH_INF_DELETE_RSP:
		os_if_ndp_iface_delete_rsp_handler(psoc, vdev, msg);
		break;
	case NDP_CONFIRM:
		os_if_ndp_confirm_ind_handler(vdev, msg);
		break;
	case NDP_INITIATOR_RSP:
		os_if_ndp_initiator_rsp_handler(vdev, msg);
		break;
	case NDP_INDICATION:
		os_if_ndp_indication_handler(vdev, msg);
		break;
	case NDP_NEW_PEER:
		os_if_new_peer_ind_handler(vdev, msg);
		break;
	case NDP_RESPONDER_RSP:
		os_if_ndp_responder_rsp_handler(vdev, msg);
		break;
	case NDP_END_RSP:
		os_if_ndp_end_rsp_handler(vdev, msg);
		break;
	case NDP_END_IND:
		os_if_ndp_end_ind_handler(vdev, msg);
		break;
	case NDP_PEER_DEPARTED:
		os_if_peer_departed_ind_handler(vdev, msg);
		break;
	case NDP_SCHEDULE_UPDATE:
		os_if_ndp_sch_update_ind_handler(vdev, msg);
		break;
	case NAN_LOCAL_SCHEDULE_RSP:
		os_if_nan_local_schedule_rsp_handler(vdev, msg);
		break;
	case NAN_PEER_SCHEDULE_RSP:
		os_if_nan_peer_schedule_rsp_handler(vdev, msg);
		break;
	case NAN_PEER_PARAMS_RSP:
		os_if_nan_peer_params_rsp_handler(vdev, msg);
		break;
	default:
		break;
	}
}

#if defined(WLAN_FEATURE_NAN) && \
	(defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE) || \
	 defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE))
/**
 * os_if_nan_process_cluster_event() - Process NAN cluster event
 * @vdev: vdev object
 * @cluster_event: cluster event information
 *
 * This function processes the cluster event and calls
 * cfg80211_nan_cluster_joined to notify the kernel/userspace.
 *
 * Return: None
 */
static void
os_if_nan_process_cluster_event(struct wlan_objmgr_vdev *vdev,
				struct nan_cluster_event *cluster_event)
{
	struct wireless_dev *wdev;
	struct vdev_osif_priv *osif_priv;
	bool new_cluster;

	if (!vdev || !cluster_event) {
		nan_err("Invalid parameters");
		return;
	}

	/* Get wireless_dev from vdev */
	osif_priv = wlan_vdev_get_ospriv(vdev);
	if (!osif_priv || !osif_priv->wdev) {
		nan_err("Failed to get wdev from vdev");
		return;
	}
	wdev = osif_priv->wdev;

	/* Determine new_cluster flag based on event type */
	if (cluster_event->event_type == NAN_CLUSTER_EVENT_STARTED) {
		new_cluster = true;
		nan_debug("NAN started new cluster");
	} else if (cluster_event->event_type == NAN_CLUSTER_EVENT_JOINED) {
		new_cluster = false;
		nan_debug("NAN joined existing cluster");
	} else {
		nan_err("Invalid cluster event type: %d",
			cluster_event->event_type);
		return;
	}

	nan_debug("Cluster event: vdev_id=%d, cluster_id=%02x:%02x:%02x:%02x:%02x:%02x, new_cluster=%d",
		  cluster_event->vdev_id,
		  cluster_event->cluster_id[0], cluster_event->cluster_id[1],
		  cluster_event->cluster_id[2], cluster_event->cluster_id[3],
		  cluster_event->cluster_id[4], cluster_event->cluster_id[5],
		  new_cluster);

	/*
	 * Call cfg80211_nan_cluster_joined to notify kernel/userspace
	 *
	 * Parameters:
	 * - wdev: wireless device
	 * - cluster_id: 6-byte cluster identifier
	 * - new_cluster: true if started new cluster, false if joined existing
	 * - gfp: GFP_KERNEL for process context (we're in work queue context)
	 */
	cfg80211_nan_cluster_joined(wdev, cluster_event->cluster_id,
				    new_cluster, GFP_KERNEL);

	return;
}
#endif

#if defined(WLAN_FEATURE_NAN) && \
	defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
/**
 * os_if_nan_next_dw_notif_handler() - Handler for NAN next DW notification
 * @vdev: VDEV object
 * @event: NAN next DW info event
 *
 * This function notifies the kernel about the next NAN discovery window
 * using cfg80211_next_nan_dw_notif().
 *
 * Return: None
 */
static void os_if_nan_next_dw_notif_handler(
	struct wlan_objmgr_vdev *vdev,
	struct nan_next_dw_info_event *event)
{
	struct vdev_osif_priv *osif_priv;
	struct wireless_dev *wdev;
	struct ieee80211_channel *chan;
	struct wlan_objmgr_pdev *pdev;
	struct pdev_osif_priv *pdev_osif_priv;
	struct wiphy *wiphy;

	if (!vdev || !event) {
		osif_err("Invalid parameters");
		return;
	}

	/* Get OSIF private structure */
	osif_priv = wlan_vdev_get_ospriv(vdev);
	if (!osif_priv || !osif_priv->wdev) {
		osif_err("OSIF priv or wdev is NULL");
		return;
	}

	wdev = osif_priv->wdev;

	/* Get wiphy from pdev */
	pdev = wlan_vdev_get_pdev(vdev);
	if (!pdev) {
		osif_err("PDEV is NULL");
		return;
	}

	pdev_osif_priv = wlan_pdev_get_ospriv(pdev);
	if (!pdev_osif_priv || !pdev_osif_priv->wiphy) {
		osif_err("PDEV OSIF priv or wiphy is NULL");
		return;
	}

	wiphy = pdev_osif_priv->wiphy;

	/* Convert frequency to ieee80211_channel */
	chan = ieee80211_get_channel(wiphy, event->channel_freq);
	if (!chan) {
		osif_err("Failed to convert frequency to channel");
		return;
	}

	osif_debug("Notifying kernel: vdev_id=%u, freq=%u",
		   event->vdev_id, event->channel_freq);

	/* Notify kernel about next NAN discovery window */
	cfg80211_next_nan_dw_notif(wdev, chan, GFP_ATOMIC);

}

/**
 * os_if_nan_dfs_channel_availability_handler() - Handler for NAN DFS channel
 *     availability indication
 * @vdev: VDEV object
 * @event: NAN DFS channel availability indication event
 *
 * Translates the firmware DFS channel availability status to the corresponding
 * nl80211_channel_evac_reason and notifies the kernel via
 * cfg80211_nan_channel_evac().
 *
 * WMI status -> nl80211_channel_evac_reason mapping:
 *   WMI_NAN_STATUS_STA_DISCONNECTED_FROM_DFS         ->
 *       NL80211_CHAN_EVAC_REASON_DFS_MASTER_MODE_STOP
 *   WMI_NAN_STATUS_NO_NAN_AVAIL_DFS_CHANNEL_DETECTED ->
 *       NL80211_CHAN_EVAC_REASON_ASSISTED_DFS_PEER_VACATE
 *   WMI_NAN_STATUS_NO_DFS_BEACONS_RECEIVED           ->
 *       NL80211_CHAN_EVAC_REASON_ASSISTED_DFS_PEER_VACATE
 *
 * Return: None
 */
static void
os_if_nan_dfs_channel_availability_handler(
	struct wlan_objmgr_vdev *vdev,
	struct nan_dfs_channel_availability_ind *event)
{
	struct vdev_osif_priv *osif_priv;
	struct wireless_dev *wdev;
	enum nl80211_channel_evac_reason reason;

	if (!vdev || !event) {
		osif_err("Invalid parameters");
		return;
	}

	osif_debug("NAN DFS channel availability: vdev_id=%u status=%u",
		   event->vdev_id, event->status);

	osif_priv = wlan_vdev_get_ospriv(vdev);
	if (!osif_priv || !osif_priv->wdev) {
		osif_err("OSIF priv or wdev is NULL");
		return;
	}

	wdev = osif_priv->wdev;

	switch (event->status) {
	case WMI_NAN_STATUS_STA_DISCONNECTED_FROM_DFS:
		reason = NL80211_CHAN_EVAC_REASON_DFS_MASTER_MODE_STOP;
		break;
	case WMI_NAN_STATUS_NO_NAN_AVAIL_DFS_CHANNEL_DETECTED:
	case WMI_NAN_STATUS_NO_DFS_BEACONS_RECEIVED:
		reason = NL80211_CHAN_EVAC_REASON_ASSISTED_DFS_PEER_VACATE;
		break;
	default:
		osif_err("Unknown DFS channel availability status: %u",
			 event->status);
		return;
	}

	osif_debug("Notifying kernel: vdev_id=%u reason=%d",
		   event->vdev_id, reason);

	cfg80211_nan_channel_evac(wdev, reason, GFP_ATOMIC);
}
#endif

int os_if_nan_register_lim_callbacks(struct wlan_objmgr_psoc *psoc,
				     struct nan_callbacks *cb_obj)
{
	return ucfg_nan_register_lim_callbacks(psoc, cb_obj);
}

void os_if_nan_post_ndi_create_rsp(struct wlan_objmgr_psoc *psoc,
				   uint8_t vdev_id, bool success)
{
	struct nan_datapath_inf_create_rsp rsp = {0};
	struct wlan_objmgr_vdev *vdev = wlan_objmgr_get_vdev_by_id_from_psoc(
						psoc, vdev_id, WLAN_NAN_ID);

	if (!vdev) {
		osif_err("vdev is null");
		return;
	}

	if (success) {
		rsp.status = NAN_DATAPATH_RSP_STATUS_SUCCESS;
		rsp.reason = 0;
		os_if_nan_datapath_event_handler(psoc, vdev,
						 NAN_DATAPATH_INF_CREATE_RSP,
						 &rsp);
	} else {
		rsp.status = NAN_DATAPATH_RSP_STATUS_ERROR;
		rsp.reason = NAN_DATAPATH_NAN_DATA_IFACE_CREATE_FAILED;
		os_if_nan_datapath_event_handler(psoc, vdev,
						 NAN_DATAPATH_INF_CREATE_RSP,
						 &rsp);
	}
	wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);
}

void os_if_nan_post_ndi_delete_rsp(struct wlan_objmgr_psoc *psoc,
				   uint8_t vdev_id, bool success)
{
	struct nan_datapath_inf_delete_rsp rsp = {0};
	struct wlan_objmgr_vdev *vdev = wlan_objmgr_get_vdev_by_id_from_psoc(
						psoc, vdev_id, WLAN_NAN_ID);
	if (!vdev) {
		osif_err("vdev is null");
		return;
	}

	if (success) {
		rsp.status = NAN_DATAPATH_RSP_STATUS_SUCCESS;
		rsp.reason = 0;
		os_if_nan_datapath_event_handler(psoc, vdev,
						 NAN_DATAPATH_INF_DELETE_RSP,
						 &rsp);
	} else {
		rsp.status = NAN_DATAPATH_RSP_STATUS_ERROR;
		rsp.reason = NAN_DATAPATH_NAN_DATA_IFACE_DELETE_FAILED;
		os_if_nan_datapath_event_handler(psoc, vdev,
						 NAN_DATAPATH_INF_DELETE_RSP,
						 &rsp);
	}
	wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);
}

static inline uint32_t osif_ndp_get_ndi_delete_rsp_len(void)
{
	uint32_t data_len = NLMSG_HDRLEN;

	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_DRV_RESPONSE_STATUS_TYPE].len);
	data_len += nla_total_size(vendor_attr_policy[
			QCA_WLAN_VENDOR_ATTR_NDP_DRV_RETURN_VALUE].len);

	return data_len;
}

void os_if_nan_ndi_session_end(struct wlan_objmgr_vdev *vdev)
{
	uint32_t data_len;
	struct sk_buff *vendor_event;
	struct wlan_objmgr_pdev *pdev = wlan_vdev_get_pdev(vdev);
	struct pdev_osif_priv *os_priv = wlan_pdev_get_ospriv(pdev);
	enum nan_datapath_state state;
	enum qca_nl80211_vendor_subcmds_index index =
		QCA_NL80211_VENDOR_SUBCMD_NDP_INDEX;

	/*
	 * The virtual adapters are stopped and closed even during
	 * driver unload or stop, the service layer is not required
	 * to be informed in that case (response is not expected)
	 */
	state = ucfg_nan_get_ndi_state(vdev);

	/*
	 * With NDP Delete Vendor command, hdd_ndi_delete function modifies NDI
	 * state to delete "NAN_DATA_NDI_DELETING_STATE".
	 * But when user issues DEL Virtual Intf cmd, hdd_ndi_delete does not
	 * call and NDI state remains to created "NAN_DATA_NDI_CREATED_STATE".
	 */
	if (state == NAN_DATA_NDI_CREATED_STATE) {
		osif_debug("NDI interface is just created: %u", state);
		return;
	} else if (state != NAN_DATA_NDI_DELETING_STATE &&
		   state != NAN_DATA_DISCONNECTED_STATE) {
		osif_err("NDI interface deleted: state: %u", state);
		return;
	}

	data_len = osif_ndp_get_ndi_delete_rsp_len();
	/* notify response to the upper layer */
	vendor_event = wlan_cfg80211_vendor_event_alloc(os_priv->wiphy, NULL,
							data_len, index,
							GFP_KERNEL);
	if (!vendor_event) {
		osif_err("wlan_cfg80211_vendor_event_alloc failed");
		return;
	}

	/* Sub vendor command goes first */
	if (nla_put_u32(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_SUBCMD,
			QCA_WLAN_VENDOR_ATTR_NDP_INTERFACE_DELETE)) {
		osif_err("VENDOR_ATTR_NDP_SUBCMD put fail");
		goto failure;
	}

	/* Transaction id */
	if (nla_put_u16(vendor_event, QCA_WLAN_VENDOR_ATTR_NDP_TRANSACTION_ID,
			ucfg_nan_get_ndp_delete_transaction_id(vdev))) {
		osif_err("VENDOR_ATTR_NDP_TRANSACTION_ID put fail");
		goto failure;
	}

	/* Status code */
	if (nla_put_u32(vendor_event,
			QCA_WLAN_VENDOR_ATTR_NDP_DRV_RESPONSE_STATUS_TYPE,
			ucfg_nan_get_ndi_delete_rsp_status(vdev))) {
		osif_err("VENDOR_ATTR_NDP_DRV_RETURN_TYPE put fail");
		goto failure;
	}

	/* Status return value */
	if (nla_put_u32(vendor_event,
			QCA_WLAN_VENDOR_ATTR_NDP_DRV_RETURN_VALUE,
			ucfg_nan_get_ndi_delete_rsp_reason(vdev))) {
		osif_err("VENDOR_ATTR_NDP_DRV_RETURN_VALUE put fail");
		goto failure;
	}

	osif_debug("delete transaction id: %u, status code: %u reason: %u",
		   ucfg_nan_get_ndp_delete_transaction_id(vdev),
		   ucfg_nan_get_ndi_delete_rsp_status(vdev),
		   ucfg_nan_get_ndi_delete_rsp_reason(vdev));

	ucfg_nan_set_ndp_delete_transaction_id(vdev, 0);
	ucfg_nan_set_ndi_state(vdev, NAN_DATA_NDI_DELETED_STATE);
	ucfg_ndi_remove_entry_from_policy_mgr(vdev);
	wlan_cfg80211_vendor_event(vendor_event, GFP_KERNEL);

	return;
failure:
	wlan_cfg80211_vendor_free_skb(vendor_event);
}

/**
 * os_if_nan_handle_sr_nan_concurrency() - Handle NAN concurrency for Spatial
 * Reuse
 * @nan_evt: NAN Event parameters
 *
 * Module calls callback to send SR event to userspace.
 *
 * Return: none
 */
#ifdef WLAN_FEATURE_SR
static void
os_if_nan_handle_sr_nan_concurrency(struct nan_event_params *nan_evt) {
	void (*nan_sr_conc_callback)(struct nan_event_params *nan_evt);
	struct nan_psoc_priv_obj *psoc_obj =
				nan_get_psoc_priv_obj(nan_evt->psoc);

	if (!psoc_obj) {
		nan_err("nan psoc priv object is NULL");
		return;
	}

	nan_sr_conc_callback = psoc_obj->cb_obj.nan_sr_concurrency_update;
	if (nan_sr_conc_callback)
		nan_sr_conc_callback(nan_evt);
}
#else
static void
os_if_nan_handle_sr_nan_concurrency(struct nan_event_params *nan_evt)
{}
#endif

/**
 * os_if_nan_discovery_event_handler() - NAN Discovery Interface event handler
 * @nan_evt: NAN Event parameters
 *
 * Module sends a NAN related vendor event to the upper layer
 *
 * Return: none
 */
static void os_if_nan_discovery_event_handler(struct nan_event_params *nan_evt)
{
	struct sk_buff *vendor_event;
	struct wlan_objmgr_pdev *pdev;
	struct pdev_osif_priv *os_priv;
	enum qca_nl80211_vendor_subcmds_index index =
		QCA_NL80211_VENDOR_SUBCMD_NAN_INDEX;
	struct wireless_dev *wdev;
	struct vdev_osif_priv *osif_priv;
	struct wlan_objmgr_vdev *vdev = NULL;

	/*
	 * Since Partial Offload chipsets have only one pdev per psoc, the first
	 * pdev from the pdev list is used.
	 */
	pdev = wlan_objmgr_get_pdev_by_id(nan_evt->psoc, 0, WLAN_NAN_ID);
	if (!pdev) {
		osif_err("null pdev");
		return;
	}
	os_if_nan_handle_sr_nan_concurrency(nan_evt);

	os_priv = wlan_pdev_get_ospriv(pdev);
	if (!os_priv) {
		osif_err(" pdev osif priv is null");
		goto fail;
	}

	vdev = wlan_objmgr_get_vdev_by_id_from_pdev(pdev, nan_evt->vdev_id,
						    WLAN_NAN_ID);
	if (!vdev) {
		osif_err("vdev is null, vdev_id: %d", nan_evt->vdev_id);
		goto fail;
	}

	osif_priv = wlan_vdev_get_ospriv(vdev);
	if (!osif_priv) {
		osif_err("osif_priv is null");
		goto fail;
	}

	wdev = osif_priv->wdev;
	if (!wdev) {
		osif_err("wireless dev is null");
		goto fail;
	}

	vendor_event = wlan_cfg80211_vendor_event_alloc(os_priv->wiphy, wdev,
							nan_evt->buf_len +
							NLMSG_HDRLEN,
							index, GFP_KERNEL);
	if (!vendor_event) {
		osif_err("wlan_cfg80211_vendor_event_alloc failed");
		goto fail;
	}

	if (nla_put(vendor_event, QCA_WLAN_VENDOR_ATTR_NAN, nan_evt->buf_len,
		    nan_evt->buf)) {
		osif_err("QCA_WLAN_VENDOR_ATTR_NAN put failed");
		wlan_cfg80211_vendor_free_skb(vendor_event);
		goto fail;
	}

	wlan_cfg80211_vendor_event(vendor_event, GFP_KERNEL);
fail:
	if (vdev)
		wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);

	wlan_objmgr_pdev_release_ref(pdev, WLAN_NAN_ID);
}

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
static
void osif_nan_register_dw_notif_cb(struct wlan_objmgr_psoc *psoc,
				   struct nan_callbacks *cb_obj)
{
	cb_obj->os_if_nan_next_dw_notif_handler =
					os_if_nan_next_dw_notif_handler;
	cb_obj->os_if_nan_dfs_channel_availability_handler =
			os_if_nan_dfs_channel_availability_handler;
}
#else
static inline
void osif_nan_register_dw_notif_cb(struct wlan_objmgr_psoc *psoc,
				   struct nan_callbacks *cb_obj)
{}
#endif

#if defined(WLAN_FEATURE_NAN) && \
	(defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE) || \
	 defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE))
static
void osif_nan_register_cluster_event_cb(struct wlan_objmgr_psoc *psoc,
					struct nan_callbacks *cb_obj)
{
	cb_obj->os_if_nan_cluster_event_handler =
					os_if_nan_process_cluster_event;
}
#else
static inline
void osif_nan_register_cluster_event_cb(struct wlan_objmgr_psoc *psoc,
					struct nan_callbacks *cb_obj)
{}
#endif

#if defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE) && defined(WLAN_FEATURE_NAN)
/**
 * os_if_nan_disc_match_indication() - Send NAN discovery match to userspace
 * @vdev: vdev object
 * @match: Match event parameters
 *
 * Return: None
 */
static void os_if_nan_disc_match_indication(struct wlan_objmgr_vdev *vdev,
					    struct nan_disc_match_event *match)
{
	struct vdev_osif_priv *osif_priv;
	struct wireless_dev *wdev;
	struct cfg80211_nan_match_params params = {};

	if (!vdev || !match) {
		osif_err("Invalid parameters");
		return;
	}

	osif_priv = wlan_vdev_get_ospriv(vdev);
	if (!osif_priv || !osif_priv->wdev) {
		osif_err("osif_priv or wdev is NULL");
		return;
	}

	wdev = osif_priv->wdev;

	osif_debug("NAN Match: inst_id=%u, peer_inst_id=%u, type=%u, peer=" QDF_MAC_ADDR_FMT,
		   match->inst_id, match->peer_inst_id,
		   match->type, QDF_MAC_ADDR_REF(match->peer_addr.bytes));

	params.addr = match->peer_addr.bytes;
	params.inst_id = (uint8_t)match->inst_id;
	params.peer_inst_id = (uint8_t)match->peer_inst_id;
	params.info_len = match->serv_spec_info_len;
	params.info = match->serv_spec_info;
	params.extra_info_len = (uint8_t)match->extra_info_len;
	params.extra_info = match->extra_info;
	params.ies_len = (uint16_t)match->ies_len;
	params.ies = match->ies;
	params.sdea_ctrl = (uint16_t)match->sdea_ctrl;
	params.bootstrap_methods = (uint16_t)match->bootstrap_methods;
	params.cipher_suites = match->cipher_suites;
	params.num_cipher_suites = (uint8_t)match->num_cipher_suites;
	params.pairing_setup = match->pairing_setup;
	params.pairing_cache = match->pairing_cache;
	params.pairing_verify = match->pairing_verify;
	params.rssi = match->rssi;
	params.rssi_valid = match->rssi_valid;
	params.cookie = match->cookie;

	switch (match->type) {
	case NAN_FUNC_TYPE_PUBLISH:
		params.type = NL80211_NAN_FUNC_PUBLISH;
		break;
	case NAN_FUNC_TYPE_SUBSCRIBE:
		params.type = NL80211_NAN_FUNC_SUBSCRIBE;
		break;
	case NAN_FUNC_TYPE_FOLLOW_UP:
		params.type = NL80211_NAN_FUNC_FOLLOW_UP;
		break;
	default:
		osif_err("Unknown NAN disc match type: %u", match->type);
		return;
	}
	cfg80211_nan_match(wdev, &params, GFP_KERNEL);

	osif_debug("NAN match indication sent to userspace");
}
#endif /* FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE && WLAN_FEATURE_NAN */

#if defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE) && defined(WLAN_FEATURE_NAN)
static
void osif_nan_register_disc_match_cb(struct wlan_objmgr_psoc *psoc,
				     struct nan_callbacks *cb_obj)
{
	cb_obj->os_if_nan_disc_match_ind = os_if_nan_disc_match_indication;
}
#else
static inline
void osif_nan_register_disc_match_cb(struct wlan_objmgr_psoc *psoc,
				     struct nan_callbacks *cb_obj)
{}
#endif

int os_if_nan_register_hdd_callbacks(struct wlan_objmgr_psoc *psoc,
				     struct nan_callbacks *cb_obj)
{
	cb_obj->os_if_ndp_event_handler = os_if_nan_datapath_event_handler;
	cb_obj->os_if_nan_event_handler = os_if_nan_discovery_event_handler;
	osif_nan_register_disc_match_cb(psoc, cb_obj);
	osif_nan_register_dw_notif_cb(psoc, cb_obj);
	osif_nan_register_cluster_event_cb(psoc, cb_obj);
	return ucfg_nan_register_hdd_callbacks(psoc, cb_obj);
}

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
/**
 * os_if_nan_copy_cfg80211_to_internal() - Copy kernel NAN config to internal
 * @internal_cfg: Pointer to internal nan_conf structure
 * @kernel_cfg: Pointer to kernel cfg80211_nan_conf structure
 *
 * This function copies NAN configuration from kernel structure to internal
 * structure, avoiding direct kernel structure usage in NAN module.
 */
static void os_if_nan_copy_cfg80211_to_internal(struct nan_conf *internal_cfg,
						struct cfg80211_nan_conf *kernel_cfg)
{
	int i;

	internal_cfg->master_pref = kernel_cfg->master_pref;
	internal_cfg->bands = kernel_cfg->bands;

	if (kernel_cfg->cluster_id) {
		qdf_mem_copy(internal_cfg->cluster_id, kernel_cfg->cluster_id,
			     NAN_CLUSTER_ID_LEN);
		internal_cfg->cluster_id_len = NAN_CLUSTER_ID_LEN;
	} else {
		internal_cfg->cluster_id_len = 0;
	}

	internal_cfg->scan_period = kernel_cfg->scan_period;
	internal_cfg->scan_dwell_time = kernel_cfg->scan_dwell_time;
	internal_cfg->discovery_beacon_interval =
		kernel_cfg->discovery_beacon_interval;

	for (i = 0; i < NAN_MAX_BANDS; i++) {
		if (kernel_cfg->band_cfgs[i].chan) {
			internal_cfg->band_cfgs[i].freq =
				kernel_cfg->band_cfgs[i].chan->center_freq;
		} else {
			internal_cfg->band_cfgs[i].freq = 0;
		}
		internal_cfg->band_cfgs[i].rssi_close =
			kernel_cfg->band_cfgs[i].rssi_close;
		internal_cfg->band_cfgs[i].rssi_middle =
			kernel_cfg->band_cfgs[i].rssi_middle;
		internal_cfg->band_cfgs[i].awake_dw_interval =
			kernel_cfg->band_cfgs[i].awake_dw_interval;
		internal_cfg->band_cfgs[i].disable_scan =
			kernel_cfg->band_cfgs[i].disable_scan;
	}

	if (kernel_cfg->extra_nan_attrs && kernel_cfg->extra_nan_attrs_len > 0) {
		internal_cfg->extra_nan_attrs_len =
			QDF_MIN(kernel_cfg->extra_nan_attrs_len,
				NAN_MAX_EXTRA_ATTRS_LEN);
		qdf_mem_copy(internal_cfg->extra_nan_attrs,
			     kernel_cfg->extra_nan_attrs,
			     internal_cfg->extra_nan_attrs_len);
	} else {
		internal_cfg->extra_nan_attrs_len = 0;
	}

	if (kernel_cfg->vendor_elems && kernel_cfg->vendor_elems_len > 0) {
		internal_cfg->vendor_elems_len =
			QDF_MIN(kernel_cfg->vendor_elems_len,
				NAN_MAX_VENDOR_ELEMS_LEN);
		qdf_mem_copy(internal_cfg->vendor_elems,
			     kernel_cfg->vendor_elems,
			     internal_cfg->vendor_elems_len);
	} else {
		internal_cfg->vendor_elems_len = 0;
	}
}

int os_if_nan_stop(struct wlan_objmgr_psoc *psoc, uint8_t vdev_id)
{
	struct nan_disable_req *nan_req;
	struct wlan_objmgr_pdev *pdev;
	QDF_STATUS status;

	nan_req = qdf_mem_malloc(sizeof(*nan_req));
	if (!nan_req)
		return -ENOMEM;

	nan_req->psoc = psoc;
	nan_req->vdev_id = vdev_id;
	pdev = wlan_objmgr_get_pdev_by_id(psoc, 0, WLAN_NAN_ID);
	if (!pdev) {
		qdf_mem_free(nan_req);
		return -EINVAL;
	}

	status = ucfg_nan_pasn_peer_delete_all(psoc);
	if (QDF_IS_STATUS_ERROR(status)) {
		wlan_objmgr_pdev_release_ref(pdev, WLAN_NAN_ID);
		qdf_mem_free(nan_req);
		return qdf_status_to_os_return(status);
	}

	status = ucfg_nan_discovery_req(nan_req, NAN_DISABLE_REQ);

	if (QDF_IS_STATUS_SUCCESS(status)) {
		osif_debug("Successfully sent NAN Disable request");
		os_if_cstats_log_disable_nan_disc_evt(pdev, vdev_id);
	} else {
		osif_err("Unable to send NAN Disable request");
	}

	wlan_objmgr_pdev_release_ref(pdev, WLAN_NAN_ID);
	qdf_mem_free(nan_req);
	return qdf_status_to_os_return(status);
}

int os_if_nan_start(struct wlan_objmgr_psoc *psoc,
		    struct wlan_objmgr_pdev *pdev, uint8_t vdev_id,
		    struct cfg80211_nan_conf *conf)
{
	struct nan_enable_req *nan_req;
	QDF_STATUS status;

	nan_req = qdf_mem_malloc(sizeof(*nan_req));
	if (!nan_req)
		return -ENOMEM;

	nan_req->psoc = psoc;
	nan_req->pdev = pdev;
	nan_req->vdev_id = vdev_id;

	if (conf->band_cfgs[NL80211_BAND_2GHZ].chan)
		nan_req->social_chan_2g_freq =
			conf->band_cfgs[NL80211_BAND_2GHZ].chan->center_freq;
	else
		nan_req->social_chan_2g_freq = 0;

	if (conf->band_cfgs[NL80211_BAND_5GHZ].chan)
		nan_req->social_chan_5g_freq =
			conf->band_cfgs[NL80211_BAND_5GHZ].chan->center_freq;
	else
		nan_req->social_chan_5g_freq = 0;

	/* Copy from kernel cfg80211_nan_conf to internal nan_conf */
	os_if_nan_copy_cfg80211_to_internal(&nan_req->nan_conf, conf);

	status = ucfg_nan_discovery_req(nan_req, NAN_ENABLE_REQ);

	if (QDF_IS_STATUS_SUCCESS(status)) {
		osif_debug("Successfully sent NAN Enable request");
		os_if_cstats_log_nan_disc_enable_req_evt(vdev_id, nan_req);
	} else {
		osif_err("Unable to send NAN Enable request");
	}

	qdf_mem_free(nan_req);
	return qdf_status_to_os_return(status);
}

/**
 * os_if_nan_change_conf() - change NAN configuration using internal nan_conf
 * @psoc: psoc object
 * @pdev: pdev object
 * @vdev_id: vdev id
 * @conf: kernel cfg80211_nan_conf with updated values
 * @changes: bitmap of changed parameters (from cfg80211)
 *
 * This function converts the kernel cfg80211_nan_conf into internal nan_conf
 * and sends a NAN_CHANGE_CONF_REQ using nan_change_conf_req.
 */
int os_if_nan_change_conf(struct wlan_objmgr_psoc *psoc,
			  struct wlan_objmgr_pdev *pdev, uint8_t vdev_id,
			  struct cfg80211_nan_conf *conf,
			  u32 changes)
{
	struct nan_change_conf_req *nan_req;
	QDF_STATUS status;

	nan_req = qdf_mem_malloc(sizeof(*nan_req));
	if (!nan_req)
		return -ENOMEM;

	nan_req->psoc = psoc;
	nan_req->pdev = pdev;
	nan_req->vdev_id = vdev_id;
	nan_req->param_bit_map = changes;

	/* Copy from kernel cfg80211_nan_conf to internal nan_conf */
	os_if_nan_copy_cfg80211_to_internal(&nan_req->nan_conf, conf);

	status = ucfg_nan_discovery_req(nan_req, NAN_CHANGE_CONF_REQ);
	if (QDF_IS_STATUS_SUCCESS(status))
		osif_debug("Successfully sent NAN change conf request");
	else
		osif_err("Unable to send NAN change conf request");

	qdf_mem_free(nan_req);
	return qdf_status_to_os_return(status);
}
#endif

static int os_if_nan_generic_req(struct wlan_objmgr_psoc *psoc,
				 struct nlattr **tb)
{
	struct nan_generic_req *nan_req;
	uint32_t buf_len;
	QDF_STATUS status;

	buf_len = nla_len(tb[QCA_WLAN_VENDOR_ATTR_NAN_CMD_DATA]);

	nan_req = qdf_mem_malloc(sizeof(*nan_req) +  buf_len);
	if (!nan_req)
		return -ENOMEM;
	qdf_mem_zero(nan_req, sizeof(*nan_req) + buf_len);

	nan_req->psoc = psoc;
	nan_req->params.request_data_len = buf_len;
	nla_memcpy(nan_req->params.request_data,
		   tb[QCA_WLAN_VENDOR_ATTR_NAN_CMD_DATA], buf_len);

	status = ucfg_nan_discovery_req(nan_req, NAN_GENERIC_REQ);

	if (QDF_IS_STATUS_SUCCESS(status))
		osif_debug("Successfully sent a NAN request");
	else
		osif_err("Unable to send a NAN request");

	qdf_mem_free(nan_req);
	return qdf_status_to_os_return(status);
}

static int os_if_process_nan_disable_req(struct wlan_objmgr_psoc *psoc,
					 struct nlattr **tb, uint8_t vdev_id)
{
	uint8_t *data;
	uint32_t data_len;
	QDF_STATUS status = QDF_STATUS_SUCCESS;
	struct wlan_objmgr_vdev *vdev;

	data = nla_data(tb[QCA_WLAN_VENDOR_ATTR_NAN_CMD_DATA]);
	data_len = nla_len(tb[QCA_WLAN_VENDOR_ATTR_NAN_CMD_DATA]);
	vdev = wlan_objmgr_get_vdev_by_id_from_psoc(psoc, vdev_id, WLAN_NAN_ID);
	if (!vdev) {
		osif_err("vdev is null for id %d", vdev_id);
		status = QDF_STATUS_E_NULL_VALUE;
		goto end;
	}

	if (QDF_NAN_DISC_MODE == wlan_vdev_mlme_get_opmode(vdev))
		status = ucfg_nan_cache_disable_req_info(psoc,
							 NAN_DISABLE_REQ_NB);
	wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);

	if (QDF_IS_STATUS_SUCCESS(status))
		status = ucfg_disable_nan_discovery(psoc, data, data_len,
						    vdev_id);

end:
	return qdf_status_to_os_return(status);
}

static int os_if_process_nan_enable_req(struct wlan_objmgr_pdev *pdev,
					struct nlattr **tb, uint8_t vdev_id)
{
	uint32_t chan_freq_2g = 0, chan_freq_5g = 0;
	uint32_t buf_len;
	QDF_STATUS status;
	uint32_t fine_time_meas_cap;
	struct nan_enable_req *nan_req;
	struct wlan_objmgr_psoc *psoc = wlan_pdev_get_psoc(pdev);

	if (tb[QCA_WLAN_VENDOR_ATTR_NAN_DISC_24GHZ_BAND_FREQ])
		chan_freq_2g =
			nla_get_u32(tb[
				QCA_WLAN_VENDOR_ATTR_NAN_DISC_24GHZ_BAND_FREQ]);
	else
		osif_debug("NAN Social channel for 2.4GHz not provided, defaulting to 0");

	if (tb[QCA_WLAN_VENDOR_ATTR_NAN_DISC_5GHZ_BAND_FREQ])
		chan_freq_5g =
			nla_get_u32(tb[
				QCA_WLAN_VENDOR_ATTR_NAN_DISC_5GHZ_BAND_FREQ]);
	else
		osif_debug("NAN Social channel for 5GHz not provided, defaulting to 0");

	if (chan_freq_2g &&
	    (!wlan_reg_is_24ghz_ch_freq(chan_freq_2g) ||
	     !wlan_reg_is_freq_enabled(pdev, chan_freq_2g,
				       REG_CURRENT_PWR_MODE) ||
	     !ucfg_is_nan_enable_allowed(psoc, chan_freq_2g, vdev_id))) {
		osif_err("NAN Enable not allowed at this moment for 2.4GHz channel %d",
			 chan_freq_2g);
		chan_freq_2g = 0;
	}

	if (chan_freq_5g &&
	    (!wlan_reg_is_5ghz_ch_freq(chan_freq_5g) ||
	     !wlan_reg_is_freq_enabled(pdev, chan_freq_5g,
				       REG_CURRENT_PWR_MODE) ||
	     !ucfg_is_nan_enable_allowed(psoc, chan_freq_5g, vdev_id))) {
		osif_err("NAN Enable not allowed at this moment for 5GHz channel %d",
			 chan_freq_5g);
		chan_freq_5g = 0;
	}

	if (!chan_freq_2g && !chan_freq_5g) {
		osif_err("NAN Enable needs at least one of 2.4GHz/5GHz social channel");
		return -EINVAL;
	}

	buf_len = nla_len(tb[QCA_WLAN_VENDOR_ATTR_NAN_CMD_DATA]);

	nan_req = qdf_mem_malloc(sizeof(*nan_req) + buf_len);
	if (!nan_req)
		return -ENOMEM;

	nan_req->social_chan_2g_freq = chan_freq_2g;
	if (chan_freq_5g)
		nan_req->social_chan_5g_freq = chan_freq_5g;
	nan_req->psoc = psoc;
	nan_req->pdev = pdev;
	nan_req->params.request_data_len = buf_len;

	ucfg_mlme_get_fine_time_meas_cap(psoc, &fine_time_meas_cap);
	nan_req->params.rtt_cap = fine_time_meas_cap;
	nan_req->params.disable_6g_nan = ucfg_get_disable_6g_nan(psoc);

	nla_memcpy(nan_req->params.request_data,
		   tb[QCA_WLAN_VENDOR_ATTR_NAN_CMD_DATA], buf_len);

	osif_debug("Sending NAN Enable Req. NAN Ch Freq: %d %d",
		   nan_req->social_chan_2g_freq, nan_req->social_chan_5g_freq);
	status = ucfg_nan_discovery_req(nan_req, NAN_ENABLE_REQ);

	if (QDF_IS_STATUS_SUCCESS(status)) {
		osif_debug("Successfully sent NAN Enable request");
		os_if_cstats_log_nan_disc_enable_req_evt(vdev_id, nan_req);
	} else {
		osif_err("Unable to send NAN Enable request");
	}

	qdf_mem_free(nan_req);
	return qdf_status_to_os_return(status);
}

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
/**
 * os_if_nan_copy_cfg80211_to_internal() - Copy kernel NAN config to internal
 * @internal_cfg: Pointer to internal nan_config structure
 * @kernel_cfg: Pointer to kernel cfg80211_nan_conf structure
 *
 * This function copies NAN configuration from kernel structure to internal
 * structure, avoiding direct kernel structure usage in NAN module.
 *
 * Return: None
 */
static void os_if_nan_copy_cfg80211_to_internal(struct nan_conf *internal_cfg,
						struct cfg80211_nan_conf *kernel_cfg)
{
	int i;

	/* Copy basic fields */
	internal_cfg->master_pref = kernel_cfg->master_pref;
	internal_cfg->bands = kernel_cfg->bands;

	/* Copy cluster ID if present */
	if (kernel_cfg->cluster_id) {
		qdf_mem_copy(internal_cfg->cluster_id, kernel_cfg->cluster_id,
			     NAN_CLUSTER_ID_LEN);
	}

	/* Copy scan parameters */
	internal_cfg->scan_period = kernel_cfg->scan_period;
	internal_cfg->scan_dwell_time = kernel_cfg->scan_dwell_time;
	internal_cfg->discovery_beacon_interval =
		kernel_cfg->discovery_beacon_interval;

	/* Copy band configurations */
	for (i = 0; i < NAN_MAX_BANDS; i++) {
		if (kernel_cfg->band_cfgs[i].chan) {
			internal_cfg->band_cfgs[i].freq =
				kernel_cfg->band_cfgs[i].chan->center_freq;
		}
		internal_cfg->band_cfgs[i].rssi_close =
			kernel_cfg->band_cfgs[i].rssi_close;
		internal_cfg->band_cfgs[i].rssi_middle =
			kernel_cfg->band_cfgs[i].rssi_middle;
		internal_cfg->band_cfgs[i].awake_dw_interval =
			kernel_cfg->band_cfgs[i].awake_dw_interval;
		internal_cfg->band_cfgs[i].disable_scan =
			kernel_cfg->band_cfgs[i].disable_scan;
	}

	/* Copy extra NAN attributes */
	if (kernel_cfg->extra_nan_attrs && kernel_cfg->extra_nan_attrs_len > 0) {
		internal_cfg->extra_nan_attrs_len =
			QDF_MIN(kernel_cfg->extra_nan_attrs_len,
				NAN_MAX_EXTRA_ATTRS_LEN);
		qdf_mem_copy(internal_cfg->extra_nan_attrs,
			     kernel_cfg->extra_nan_attrs,
			     internal_cfg->extra_nan_attrs_len);
	}

	/* Copy vendor elements */
	if (kernel_cfg->vendor_elems && kernel_cfg->vendor_elems_len > 0) {
		internal_cfg->vendor_elems_len =
			QDF_MIN(kernel_cfg->vendor_elems_len,
				NAN_MAX_VENDOR_ELEMS_LEN);
		qdf_mem_copy(internal_cfg->vendor_elems,
			     kernel_cfg->vendor_elems,
			     internal_cfg->vendor_elems_len);
	}
}

int os_if_nan_stop(struct wlan_objmgr_psoc *psoc, uint8_t vdev_id)
{
	struct nan_disable_req *nan_req;
	struct wlan_objmgr_pdev *pdev;
	QDF_STATUS status;

	nan_req = qdf_mem_malloc(sizeof(*nan_req));
	if (!nan_req)
		return -ENOMEM;

	nan_req->psoc = psoc;
	nan_req->vdev_id = vdev_id;
	pdev = wlan_objmgr_get_pdev_by_id(psoc, 0, WLAN_NAN_ID);
	if (!pdev) {
		qdf_mem_free(nan_req);
		return -EINVAL;
	}

	status = ucfg_nan_discovery_req(nan_req, NAN_DISABLE_REQ);

	if (QDF_IS_STATUS_SUCCESS(status)) {
		osif_debug("Successfully sent NAN Disable request");
		os_if_cstats_log_disable_nan_disc_evt(pdev, vdev_id);
	} else {
		osif_err("Unable to send NAN Disable request");
	}

	wlan_objmgr_pdev_release_ref(pdev, WLAN_NAN_ID);
	qdf_mem_free(nan_req);
	return qdf_status_to_os_return(status);
}

int os_if_nan_start(struct wlan_objmgr_psoc *psoc,
		    struct wlan_objmgr_pdev *pdev, uint8_t vdev_id,
		    struct cfg80211_nan_conf *conf)
{
	struct nan_enable_req *nan_req;
	QDF_STATUS status;

	if (!psoc || !pdev || !conf) {
		osif_err("Invalid parameters: psoc/pdev/conf is NULL");
		return -EINVAL;
	}

	nan_req = qdf_mem_malloc(sizeof(*nan_req));
	if (!nan_req)
		return -ENOMEM;

	nan_req->psoc = psoc;
	nan_req->pdev = pdev;
	nan_req->vdev_id = vdev_id;
	nan_req->social_chan_2g_freq = 0;
	nan_req->social_chan_5g_freq = 0;

	/* Copy from kernel cfg80211_nan_conf to internal nan_config */
	os_if_nan_copy_cfg80211_to_internal(&nan_req->nan_conf, conf);

	status = ucfg_nan_discovery_req(nan_req, NAN_ENABLE_REQ);

	if (QDF_IS_STATUS_SUCCESS(status)) {
		osif_debug("Successfully sent NAN Enable request");
		os_if_cstats_log_nan_disc_enable_req_evt(vdev_id, nan_req);
	} else {
		osif_err("Unable to send NAN Enable request");
	}

	qdf_mem_free(nan_req);
	return qdf_status_to_os_return(status);
}

int os_if_nan_change_conf(struct wlan_objmgr_psoc *psoc,
			  struct wlan_objmgr_pdev *pdev, uint8_t vdev_id,
			  struct cfg80211_nan_conf *conf,
			  u32 changes)
{
	struct nan_change_conf_req *nan_req;
	QDF_STATUS status;

	nan_req = qdf_mem_malloc(sizeof(*nan_req));
	if (!nan_req)
		return -ENOMEM;

	nan_req->psoc = psoc;
	nan_req->pdev = pdev;
	nan_req->vdev_id = vdev_id;
	nan_req->param_bit_map = changes;
	os_if_nan_copy_cfg80211_to_internal(&nan_req->nan_conf, conf);

	status = ucfg_nan_discovery_req(nan_req, NAN_CHANGE_CONF_REQ);
	if (QDF_IS_STATUS_SUCCESS(status))
		osif_debug("Successfully sent NAN change conf request");
	else
		osif_err("Unable to send NAN change conf request");

	qdf_mem_free(nan_req);
	return qdf_status_to_os_return(status);
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 18, 0))
#define NAN_LOCAL_SCHEDULE_TIMEOUT_MS 4000
int os_if_nan_process_local_schedule(uint8_t vdev_id,
				     struct wlan_objmgr_psoc *psoc,
				     struct cfg80211_nan_local_sched *sched)
{
	struct nan_local_sched_params ucfg_params;
	struct nan_psoc_priv_obj *psoc_priv;
	struct osif_request *request = NULL;
	struct wlan_objmgr_vdev *vdev;
	QDF_STATUS status;
	int ret;
	uint8_t i;
	uint16_t slot_idx;
	const struct cfg80211_nan_channel *cfg_chan;
	static const struct osif_request_params req_params = {
		.priv_size = 0,
		.timeout_ms = NAN_LOCAL_SCHEDULE_TIMEOUT_MS,
	};

	/* Validate input parameters */
	if (!psoc) {
		osif_err("psoc is NULL");
		return -EINVAL;
	}

	if (!sched) {
		osif_err("Invalid schedule parameter");
		return -EINVAL;
	}

	/* Validate channel count early */
	if (sched->n_channels > NAN_MAX_CHANNELS) {
		osif_err("Invalid channel count: %u (max: %u)",
			 sched->n_channels, NAN_MAX_CHANNELS);
		return -EINVAL;
	}

	/* Initialize UCFG parameters directly */
	qdf_mem_zero(&ucfg_params, sizeof(ucfg_params));
	ucfg_params.vdev_id = vdev_id;
	ucfg_params.psoc = psoc;
	ucfg_params.num_channels = sched->n_channels;

	/* Convert schedule slots directly */
	for (slot_idx = 0; slot_idx < NAN_MAX_SCHEDULE_SLOTS; slot_idx++)
		ucfg_params.schedule[slot_idx] = sched->schedule[slot_idx];

	/* Convert channels directly to UCFG format */
	cfg_chan = sched->nan_channels;
	for (i = 0; i < sched->n_channels; i++) {
		ucfg_params.ch[i].freq = cfg_chan[i].chandef.chan->center_freq;

		/* Convert and validate bandwidth */
		switch (cfg_chan[i].chandef.width) {
		case NL80211_CHAN_WIDTH_20:
			ucfg_params.ch[i].ch_width = CH_WIDTH_20MHZ;
			break;
		case NL80211_CHAN_WIDTH_40:
			ucfg_params.ch[i].ch_width = CH_WIDTH_40MHZ;
			break;
		case NL80211_CHAN_WIDTH_80:
			ucfg_params.ch[i].ch_width = CH_WIDTH_80MHZ;
			break;
		case NL80211_CHAN_WIDTH_160:
			ucfg_params.ch[i].ch_width = CH_WIDTH_160MHZ;
			break;
		default:
			osif_err("Unsupported bandwidth: %d for channel %u",
				 cfg_chan[i].chandef.width, i);
			return -EINVAL;
		}

		ucfg_params.ch[i].rx_nss = cfg_chan[i].rx_nss;
		qdf_mem_copy(ucfg_params.ch[i].channel_entry,
			     cfg_chan[i].channel_entry,
			     NAN_CHANNEL_ENTRY_LEN);
		ucfg_params.ch[i].channel_entry_len = NAN_CHANNEL_ENTRY_LEN;
		ucfg_params.ch[i].center_freq1 =
			cfg_chan[i].chandef.center_freq1;
		ucfg_params.ch[i].center_freq2 =
			cfg_chan[i].chandef.center_freq2;

		osif_debug("i%d freq%d bw%d rx_nss%d cf1%d cf2%d chan entry",
			   i, cfg_chan[i].chandef.chan->center_freq,
			   cfg_chan[i].chandef.width, cfg_chan[i].rx_nss,
			   cfg_chan[i].chandef.center_freq1,
			   cfg_chan[i].chandef.center_freq2);

		QDF_TRACE_HEX_DUMP(QDF_MODULE_ID_HDD, QDF_TRACE_LEVEL_DEBUG,
				   cfg_chan[i].channel_entry,
				   NAN_CHANNEL_ENTRY_LEN);
	}

	/* Allocate request for waiting on response */
	request = osif_request_alloc(&req_params);
	if (!request) {
		osif_err("Request allocation failure");
		return -ENOMEM;
	}

	psoc_priv = nan_get_psoc_priv_obj(psoc);
	if (!psoc_priv) {
		osif_err("psoc_nan_obj is null");
		osif_request_put(request);
		return -EINVAL;
	}

	psoc_priv->nan_local_sched_ctx = osif_request_cookie(request);

	/* Send to lower layers */
	status = ucfg_nan_set_local_schedule(&ucfg_params);
	if (QDF_IS_STATUS_ERROR(status)) {
		osif_err("Failed to set local schedule: %d", status);
		ret = -EIO;
		goto end;
	}

	/* Wait for response */
	ret = osif_request_wait_for_response(request);
	if (ret) {
		osif_err("NAN local schedule request timed out: %d", ret);
		ret = -ETIMEDOUT;
		goto end;
	}

	vdev = wlan_objmgr_get_vdev_by_id_from_psoc(psoc, vdev_id,
						    WLAN_NAN_ID);
	if (!vdev) {
		osif_err("vdev is null for vdev_id: %d", vdev_id);
		ret = -EINVAL;
		goto end;
	}

	if (ucfg_nan_get_local_sched_rsp_status(vdev) !=
					NAN_DATAPATH_RSP_STATUS_SUCCESS) {
		osif_err("NAN local schedule configuration failed");
		ret = -EINVAL;
	}

	wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);

end:
	osif_request_put(request);
	psoc_priv->nan_local_sched_ctx = NULL;

	return ret;
}
#endif /* (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 18, 0)) */
#endif /* WLAN_FEATURE_NAN && FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE */

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)
int os_if_nan_process_peer_schedule(uint8_t vdev_id,
				    struct wlan_objmgr_psoc *psoc,
				    struct cfg80211_nan_peer_sched *sched)
{
	struct nan_peer_sched_params *ucfg_params;
	struct nan_psoc_priv_obj *psoc_priv;
	struct osif_request *request = NULL;
	struct wlan_objmgr_vdev *vdev;
	QDF_STATUS status;
	int ret;
	uint8_t i, j;
	size_t req_size;
	static const struct osif_request_params req_params = {
		.priv_size = 0,
		.timeout_ms = NAN_LOCAL_SCHEDULE_TIMEOUT_MS,
	};

	/* Validate input parameters */
	if (!psoc) {
		osif_err("psoc is NULL");
		return -EINVAL;
	}

	if (!sched) {
		osif_err("Invalid schedule parameter");
		return -EINVAL;
	}

	/* Validate channel count early */
	if (sched->n_channels > NAN_MAX_CHANNELS) {
		osif_err("Invalid channel count: %u (max: %u)",
			 sched->n_channels, NAN_MAX_CHANNELS);
		return -EINVAL;
	}

	req_size = sizeof(*ucfg_params) + sched->ulw_size;
	ucfg_params = qdf_mem_malloc(req_size);
	if (!ucfg_params)
		return -ENOMEM;

	ucfg_params->vdev_id = vdev_id;
	ucfg_params->psoc = psoc;
	qdf_mem_copy(ucfg_params->peer_addr.bytes, sched->peer_addr,
		     QDF_MAC_ADDR_SIZE);
	ucfg_params->seq_id = sched->seq_id;
	ucfg_params->committed_dw = sched->committed_dw;
	ucfg_params->max_chan_switch = sched->max_chan_switch;
	ucfg_params->ulw_size = sched->ulw_size;
	ucfg_params->num_channels = sched->n_channels;

	qdf_mem_copy(ucfg_params->init_ulw, sched->init_ulw,
		     ucfg_params->ulw_size);

	for (i = 0; i < ucfg_params->num_channels; i++) {
		struct cfg80211_nan_channel *cfg_chan = &sched->nan_channels[i];

		ucfg_params->nan_channels[i].freq =
					cfg_chan->chandef.chan->center_freq;
		switch (cfg_chan->chandef.width) {
		case NL80211_CHAN_WIDTH_20:
			ucfg_params->nan_channels[i].ch_width = CH_WIDTH_20MHZ;
			break;
		case NL80211_CHAN_WIDTH_40:
			ucfg_params->nan_channels[i].ch_width = CH_WIDTH_40MHZ;
			break;
		case NL80211_CHAN_WIDTH_80:
			ucfg_params->nan_channels[i].ch_width = CH_WIDTH_80MHZ;
			break;
		case NL80211_CHAN_WIDTH_160:
			ucfg_params->nan_channels[i].ch_width = CH_WIDTH_160MHZ;
			break;
		default:
			osif_err("Unsupported bandwidth: %d for channel %u",
				 cfg_chan->chandef.width, i);
			qdf_mem_free(ucfg_params);
			return -EINVAL;
		}

		ucfg_params->nan_channels[i].rx_nss = cfg_chan->rx_nss;
		qdf_mem_copy(ucfg_params->nan_channels[i].channel_entry,
			     cfg_chan->channel_entry, NAN_CHANNEL_ENTRY_LEN);
		ucfg_params->nan_channels[i].channel_entry_len =
							NAN_CHANNEL_ENTRY_LEN;
		ucfg_params->nan_channels[i].center_freq1 =
			cfg_chan->chandef.center_freq1;
		ucfg_params->nan_channels[i].center_freq2 =
			cfg_chan->chandef.center_freq2;

		osif_debug("i%d freq%d bw%d rx_nss%d cf1%d cf2%d chan entry",
			   i, cfg_chan->chandef.chan->center_freq,
			   cfg_chan->chandef.width, cfg_chan->rx_nss,
			   cfg_chan->chandef.center_freq1,
			   cfg_chan->chandef.center_freq2);

		QDF_TRACE_HEX_DUMP(QDF_MODULE_ID_HDD, QDF_TRACE_LEVEL_DEBUG,
				   cfg_chan->channel_entry,
				   NAN_CHANNEL_ENTRY_LEN);
	}

	for (i = 0; i < CFG80211_NAN_MAX_PEER_MAPS; i++) {
		ucfg_params->maps[i].map_id = sched->maps[i].map_id;
		for (j = 0; j < NAN_MAX_SCHEDULE_SLOTS; j++)
			ucfg_params->maps[i].schedule[j] =
						sched->maps[i].schedule[j];
	}

	/* Allocate request for waiting on response */
	request = osif_request_alloc(&req_params);
	if (!request) {
		osif_err("Request allocation failure");
		qdf_mem_free(ucfg_params);
		return -ENOMEM;
	}

	psoc_priv = nan_get_psoc_priv_obj(psoc);
	if (!psoc_priv) {
		osif_err("psoc_nan_obj is null");
		osif_request_put(request);
		qdf_mem_free(ucfg_params);
		return -EINVAL;
	}

	psoc_priv->nan_peer_sched_ctx = osif_request_cookie(request);

	/* Send to lower layers */
	status = ucfg_nan_set_peer_schedule(ucfg_params);
	if (QDF_IS_STATUS_ERROR(status)) {
		osif_err("Failed to set peer schedule: %d", status);
		ret = -EIO;
		goto end;
	}

	/* Wait for response */
	ret = osif_request_wait_for_response(request);
	if (ret) {
		osif_err("NAN peer schedule request timed out: %d", ret);
		ret = -ETIMEDOUT;
		goto end;
	}

	vdev = wlan_objmgr_get_vdev_by_id_from_psoc(psoc, vdev_id,
						    WLAN_NAN_ID);
	if (!vdev) {
		osif_err("vdev is null for vdev_id: %d", vdev_id);
		ret = -EINVAL;
		goto end;
	}

	if (ucfg_nan_get_peer_sched_rsp_status(vdev) !=
					NAN_DATAPATH_RSP_STATUS_SUCCESS) {
		osif_err("NAN peer schedule configuration failed");
		ret = -EINVAL;
	}

	wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);

end:
	osif_request_put(request);
	psoc_priv->nan_peer_sched_ctx = NULL;
	qdf_mem_free(ucfg_params);

	return ret;
}

/**
 * os_if_nan_convert_sta_flags_to_peer_flags() - Convert NL80211 STA flags to
 * NAN peer flags
 * @sta_flags_set: Station flags set from kernel (NL80211_STA_FLAG_*)
 *
 * This function converts kernel NL80211_STA_FLAG_* flags to NAN peer flags.
 * The mapping is:
 * - NL80211_STA_FLAG_MFP -> NAN_PEER_FLAG_PMF
 * - NL80211_STA_FLAG_AUTHENTICATED -> NAN_PEER_FLAG_AUTHENTICATED
 * - NL80211_STA_FLAG_ASSOCIATED -> NAN_PEER_FLAG_ASSOCIATED
 * - NL80211_STA_FLAG_AUTHORIZED -> NAN_PEER_FLAG_AUTHORIZED
 *
 * Return: Converted NAN peer flags
 */
static uint32_t
os_if_nan_convert_sta_flags_to_peer_flags(uint32_t sta_flags_set)
{
	uint32_t peer_flags = 0;

	if (sta_flags_set & BIT(NL80211_STA_FLAG_MFP))
		peer_flags |= NAN_PEER_FLAG_PMF;

	if (sta_flags_set & BIT(NL80211_STA_FLAG_AUTHENTICATED))
		peer_flags |= NAN_PEER_FLAG_AUTHENTICATED;

	if (sta_flags_set & BIT(NL80211_STA_FLAG_ASSOCIATED))
		peer_flags |= NAN_PEER_FLAG_ASSOCIATED;

	if (sta_flags_set & BIT(NL80211_STA_FLAG_AUTHORIZED))
		peer_flags |= NAN_PEER_FLAG_AUTHORIZED;

	return peer_flags;
}

#ifdef WLAN_LINK_STA_PARAMS_PRESENT
/**
 * os_if_nan_extract_peer_caps() - Extract peer capabilities from params
 * @params: Station parameters
 * @peer_cap: Buffer to store capabilities
 * @max_len: Maximum length of buffer
 *
 * Return: Length of capabilities extracted
 */
static uint32_t os_if_nan_extract_peer_caps(struct station_parameters *params,
					    uint8_t *peer_cap,
					    uint32_t max_len)
{
	uint32_t len = 0;
	uint8_t *buf = peer_cap;
	const uint8_t *he_capa;
	uint32_t he_capa_len;
	const uint8_t *eht_capa;
	uint32_t eht_capa_len;
	uint32_t remaining;
	uint32_t ext_ie_len;

	if (!params || !peer_cap || !max_len)
		return 0;

	/* HT Capability */
	if (params->link_sta_params.ht_capa) {
		if (len + 2 + sizeof(struct htcap_cmn_ie) <= max_len) {
			*buf++ = WLAN_EID_HT_CAPABILITY;
			*buf++ = sizeof(struct htcap_cmn_ie);
			qdf_mem_copy(buf, params->link_sta_params.ht_capa,
				     sizeof(struct htcap_cmn_ie));
			buf += sizeof(struct htcap_cmn_ie);
			len += 2 + sizeof(struct htcap_cmn_ie);
		}
	}

	/* VHT Capability */
	if (params->link_sta_params.vht_capa) {
		if (len + 2 + sizeof(struct vhtcap) <= max_len) {
			*buf++ = WLAN_EID_VHT_CAPABILITY;
			*buf++ = sizeof(struct vhtcap);
			qdf_mem_copy(buf, params->link_sta_params.vht_capa,
				     sizeof(struct vhtcap));
			buf += sizeof(struct vhtcap);
			len += 2 + sizeof(struct vhtcap);
		}
	}

	he_capa = params->link_sta_params.he_capa;
	he_capa_len = params->link_sta_params.he_capa_len;
	eht_capa = params->link_sta_params.eht_capa;
	eht_capa_len = params->link_sta_params.eht_capa_len;

	/*
	 * HE/EHT capabilities are passed by cfg80211 as element body
	 * payload only (no EID or LEN prefix). Construct the full
	 * extended IE (EID=255 + LEN + EXT_ID + payload) before
	 * appending to the peer capability buffer, consistent with the
	 * HT/VHT handling above.
	 *
	 * he_capa_len/eht_capa_len are attacker/peer influenced, so the
	 * remaining-space check below only ever subtracts/compares
	 * already-bounded quantities instead of adding them to len,
	 * to avoid an unsigned integer overflow masking a buffer
	 * overflow in the qdf_mem_copy() below. The computed IE length
	 * is also validated to fit the single-byte 802.11 IE length
	 * field before use, since silently truncating it would produce
	 * a malformed IE instead of a memory-safety issue.
	 */
	remaining = (max_len > len) ? max_len - len : 0;
	ext_ie_len = sizeof(struct extn_ie_header) -
		     sizeof(struct ie_header) + he_capa_len;
	if (he_capa && he_capa_len >= sizeof(struct ieee80211_he_cap_elem) &&
	    he_capa_len <= remaining &&
	    sizeof(struct extn_ie_header) <= remaining - he_capa_len &&
	    ext_ie_len <= U8_MAX) {
		*buf++ = WLAN_EID_EXTENSION;
		*buf++ = (uint8_t)ext_ie_len;
		*buf++ = WLAN_EID_EXT_HE_CAPABILITY;
		qdf_mem_copy(buf, he_capa, he_capa_len);
		buf += he_capa_len;
		len += sizeof(struct extn_ie_header) + he_capa_len;
	}

	remaining = (max_len > len) ? max_len - len : 0;
	ext_ie_len = sizeof(struct extn_ie_header) -
		     sizeof(struct ie_header) + eht_capa_len;
	if (eht_capa &&
	    eht_capa_len >= sizeof(struct ieee80211_eht_cap_elem_fixed) &&
	    eht_capa_len <= remaining &&
	    sizeof(struct extn_ie_header) <= remaining - eht_capa_len &&
	    ext_ie_len <= U8_MAX) {
		*buf++ = WLAN_EID_EXTENSION;
		*buf++ = (uint8_t)ext_ie_len;
		*buf++ = WLAN_EID_EXT_EHT_CAPABILITY;
		qdf_mem_copy(buf, eht_capa, eht_capa_len);
		buf += eht_capa_len;
		len += sizeof(struct extn_ie_header) + eht_capa_len;
	}

	return len;
}
#else
static uint32_t os_if_nan_extract_peer_caps(struct station_parameters *params,
					    uint8_t *peer_cap,
					    uint32_t max_len)
{
	return 0;
}
#endif /* WLAN_LINK_STA_PARAMS_PRESENT */

#define NAN_PEER_PARAMS_MAX_CAP_LEN 512
int os_if_nan_process_peer_params(uint8_t vdev_id,
				  struct wlan_objmgr_psoc *psoc,
				  struct station_parameters *params,
				  struct qdf_mac_addr *mac_addr)
{
	struct nan_peer_params_req *ucfg_params;
	struct nan_psoc_priv_obj *psoc_priv;
	struct osif_request *request = NULL;
	struct wlan_objmgr_vdev *vdev;
	QDF_STATUS status;
	int ret;
	size_t req_size;
	uint8_t *peer_cap_buf = NULL;
	uint32_t peer_cap_len = 0;
	static const struct osif_request_params req_params = {
		.priv_size = 0,
		.timeout_ms = NAN_LOCAL_SCHEDULE_TIMEOUT_MS,
	};

	/* Validate input parameters */
	if (!psoc) {
		osif_err("psoc is NULL");
		return -EINVAL;
	}

	if (!mac_addr) {
		osif_err("mac addr is NULL");
		return -EINVAL;
	}

	if (!params) {
		osif_err("Invalid peer params");
		return -EINVAL;
	}

	peer_cap_buf = qdf_mem_malloc(NAN_PEER_PARAMS_MAX_CAP_LEN);
	if (!peer_cap_buf)
		return -ENOMEM;

	peer_cap_len = os_if_nan_extract_peer_caps(params, peer_cap_buf,
						   NAN_PEER_PARAMS_MAX_CAP_LEN);

	req_size = sizeof(*ucfg_params) + peer_cap_len;
	ucfg_params = qdf_mem_malloc(req_size);
	if (!ucfg_params) {
		qdf_mem_free(peer_cap_buf);
		return -ENOMEM;
	}

	if (params->nmi_mac) {
		qdf_mem_copy(ucfg_params->peer_nmi_addr.bytes, params->nmi_mac,
			     QDF_MAC_ADDR_SIZE);
		qdf_mem_copy(ucfg_params->peer_ndi_mac_addr.bytes,
			     mac_addr->bytes, QDF_MAC_ADDR_SIZE);
	} else {
		qdf_mem_copy(ucfg_params->peer_nmi_addr.bytes,
			     mac_addr->bytes, QDF_MAC_ADDR_SIZE);
	}

	ucfg_params->vdev_id = vdev_id;
	ucfg_params->psoc = psoc;
	ucfg_params->peer_flags =
		os_if_nan_convert_sta_flags_to_peer_flags(
							params->sta_flags_set);
	ucfg_params->peer_cap_len = peer_cap_len;

	if (peer_cap_len)
		qdf_mem_copy(ucfg_params->peer_cap, peer_cap_buf,
			     peer_cap_len);

	qdf_mem_free(peer_cap_buf);

	/* Allocate request for waiting on response */
	request = osif_request_alloc(&req_params);
	if (!request) {
		osif_err("Request allocation failure");
		qdf_mem_free(ucfg_params);
		return -ENOMEM;
	}

	psoc_priv = nan_get_psoc_priv_obj(psoc);
	if (!psoc_priv) {
		osif_err("psoc_nan_obj is null");
		osif_request_put(request);
		qdf_mem_free(ucfg_params);
		return -EINVAL;
	}

	psoc_priv->nan_peer_params_ctx = osif_request_cookie(request);

	/* Send to lower layers */
	status = ucfg_nan_req_peer_params(ucfg_params);
	if (QDF_IS_STATUS_ERROR(status)) {
		osif_err("Failed to req peer params: %d", status);
		ret = -EIO;
		goto end;
	}

	/* Wait for response */
	ret = osif_request_wait_for_response(request);
	if (ret) {
		osif_err("NAN peer params request timed out: %d", ret);
		ret = -ETIMEDOUT;
		goto end;
	}

	vdev = wlan_objmgr_get_vdev_by_id_from_psoc(psoc, vdev_id,
						    WLAN_NAN_ID);
	if (!vdev) {
		osif_err("vdev is null for vdev_id: %d", vdev_id);
		ret = -EINVAL;
		goto end;
	}

	if (ucfg_nan_get_peer_params_rsp_status(vdev) !=
					NAN_DATAPATH_RSP_STATUS_SUCCESS) {
		osif_err("NAN peer params configuration failed");
		ret = -EINVAL;
	}

	wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);

end:
	osif_request_put(request);
	psoc_priv->nan_peer_params_ctx = NULL;
	qdf_mem_free(ucfg_params);

	return ret;
}

int os_if_nan_ndi_peer_create(uint8_t vdev_id,
			      struct wlan_objmgr_psoc *psoc,
			      struct qdf_mac_addr *peer_mac)
{
	QDF_STATUS status;
	static const struct osif_request_params req_params = {
		.priv_size = 0,
		.timeout_ms = NAN_LOCAL_SCHEDULE_TIMEOUT_MS,
	};
	struct osif_request *request = NULL;
	int ret;

	if (!psoc) {
		osif_err("psoc is NULL");
		return -EINVAL;
	}

	if (!peer_mac) {
		osif_err("peer_mac is NULL");
		return -EINVAL;
	}

	osif_debug("Creating NDI peer: vdev_id=%u, peer_mac=" QDF_MAC_ADDR_FMT,
		   vdev_id, QDF_MAC_ADDR_REF(peer_mac->bytes));

	/*
	 * When NMI == NDI the peer already exists on the NAN discovery vdev.
	 * Delete it synchronously here, before posting the NDI peer-create
	 * request, so firmware has fully processed the delete before the
	 * create arrives -- avoiding the race that arises when both happen
	 * inside the WMA/scheduler context.
	 */
	if (ucfg_nan_is_peer_exist_for_opmode(psoc, peer_mac,
					      QDF_NAN_DISC_MODE)) {
		struct wlan_objmgr_peer *nmi_peer;
		uint8_t nmi_vdev_id;

		nmi_peer = wlan_objmgr_get_peer_by_mac(psoc, peer_mac->bytes,
						       WLAN_NAN_ID);
		if (!nmi_peer) {
			osif_err("NMI peer " QDF_MAC_ADDR_FMT " not in objmgr",
				 QDF_MAC_ADDR_REF(peer_mac->bytes));
			return -EINVAL;
		}
		nmi_vdev_id = wlan_vdev_get_id(wlan_peer_get_vdev(nmi_peer));
		wlan_objmgr_peer_release_ref(nmi_peer, WLAN_NAN_ID);

		osif_debug("NMI peer " QDF_MAC_ADDR_FMT " on disc vdev %d",
			   QDF_MAC_ADDR_REF(peer_mac->bytes), nmi_vdev_id);

		status = ucfg_nan_send_delete_pasn_peer(psoc, nmi_vdev_id,
							peer_mac);
		if (QDF_IS_STATUS_ERROR(status)) {
			osif_err("Failed to delete NMI peer before NDI create, status: %d",
				 status);
			return qdf_status_to_os_return(status);
		}

		status = ucfg_nan_add_peer_in_migrated_addr_list(psoc,
								 nmi_vdev_id,
								 peer_mac);
		if (QDF_IS_STATUS_ERROR(status))
			osif_err("Failed to record migration " QDF_MAC_ADDR_FMT,
				 QDF_MAC_ADDR_REF(peer_mac->bytes));
	}

	status = ucfg_nan_ndi_peer_create(psoc, vdev_id, peer_mac);
	if (status == QDF_STATUS_E_ALREADY)
		return 0;
	if (QDF_IS_STATUS_ERROR(status))
		return qdf_status_to_os_return(status);

	/* Allocate request for waiting on response */
	request = osif_request_alloc(&req_params);
	if (!request) {
		osif_err("Request allocation failure");
		return -ENOMEM;
	}

	nan_set_ndp_peer_create_ctx(psoc, osif_request_cookie(request));

	/* Wait for response */
	ret = osif_request_wait_for_response(request);
	if (ret) {
		osif_err("NAN peer params request timed out: %d", ret);
		goto end;
	}

	osif_debug("NDI peer created successfully");
	ret = 0;
end:
	osif_request_put(request);
	nan_set_ndp_peer_create_ctx(psoc, NULL);
	return ret;
}
#endif /* WLAN_FEATURE_NAN && FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE */

int os_if_process_nan_req(struct wlan_objmgr_pdev *pdev, uint8_t vdev_id,
			  const void *data, int data_len)
{
	uint32_t nan_subcmd;
	struct nlattr *tb[QCA_WLAN_VENDOR_ATTR_NAN_PARAMS_MAX + 1];
	struct wlan_objmgr_psoc *psoc = wlan_pdev_get_psoc(pdev);

	if (wlan_cfg80211_nla_parse(tb, QCA_WLAN_VENDOR_ATTR_NAN_PARAMS_MAX,
				    data, data_len, nan_attr_policy)) {
		osif_err("Invalid NAN vendor command attributes");
		return -EINVAL;
	}

	if (!tb[QCA_WLAN_VENDOR_ATTR_NAN_CMD_DATA]) {
		osif_err("NAN cmd data missing!");
		return -EINVAL;
	}

	/*
	 * If target does not support NAN DBS, stop the opportunistic timer.
	 * Opportunistic timer gets triggered as soon as a DBS use case is
	 * completed and hw_mode would be set to SMM when the timer(5 seconds)
	 * expires.
	 * This is to make sure that HW mode is not set to DBS by NAN Enable
	 * request. NAN state machine will remain unaffected in this case.
	 */
	if (!NAN_CONCURRENCY_SUPPORTED(psoc))
		policy_mgr_check_and_stop_opportunistic_timer(psoc, vdev_id);

	/*
	 * Send all requests other than Enable/Disable as type GENERIC.
	 * These will be treated as passthrough by the driver.
	 */
	if (!tb[QCA_WLAN_VENDOR_ATTR_NAN_SUBCMD_TYPE])
		return os_if_nan_generic_req(psoc, tb);

	nan_subcmd = nla_get_u32(tb[QCA_WLAN_VENDOR_ATTR_NAN_SUBCMD_TYPE]);

	switch (nan_subcmd) {
	case QCA_WLAN_NAN_EXT_SUBCMD_TYPE_ENABLE_REQ:
		return os_if_process_nan_enable_req(pdev, tb, vdev_id);
	case QCA_WLAN_NAN_EXT_SUBCMD_TYPE_DISABLE_REQ:
		os_if_cstats_log_disable_nan_disc_evt(pdev, vdev_id);
		return os_if_process_nan_disable_req(psoc, tb, vdev_id);
	default:
		osif_err("Unrecognized NAN subcmd type(%d)", nan_subcmd);
		return -EINVAL;
	}
}

#if defined(WLAN_FEATURE_NAN) && defined(FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE)

#define NAN_PEER_DELETE_TIMEOUT_MS 4000
int os_if_nan_process_del_sta(uint8_t vdev_id,
			      struct wlan_objmgr_psoc *psoc,
			      const uint8_t *peer_addr)
{
	struct nan_del_sta_params *params;
	QDF_STATUS status;
	static const struct osif_request_params req_params = {
		.priv_size = 0,
		.timeout_ms = NAN_PEER_DELETE_TIMEOUT_MS,
	};
	struct osif_request *request = NULL;
	int ret;

	if (!psoc || !peer_addr) {
		osif_err("Invalid input parameters");
		return -EINVAL;
	}

	/* Validate peer address is not all zeros */
	if (qdf_is_macaddr_zero((struct qdf_mac_addr *)peer_addr)) {
		osif_err("Invalid peer MAC address (all zeros)");
		return -EINVAL;
	}

	/* Allocate request structure */
	params = qdf_mem_malloc(sizeof(*params));
	if (!params) {
		osif_err("Failed to allocate memory for del_sta params");
		return -ENOMEM;
	}

	/* Populate parameters */
	params->vdev_id = vdev_id;
	params->psoc = psoc;
	qdf_mem_copy(&params->peer_addr, peer_addr, QDF_MAC_ADDR_SIZE);

	osif_debug("Deleting NAN peer: " QDF_MAC_ADDR_FMT " on vdev %d",
		   QDF_MAC_ADDR_REF(peer_addr), vdev_id);

	/* Call UCFG layer */
	status = ucfg_nan_del_sta(psoc, params);
	if (QDF_IS_STATUS_ERROR(status)) {
		osif_err("Failed to delete NAN peer, status: %d", status);
		ret = qdf_status_to_os_return(status);
		goto end;
	}

	/* Allocate request for waiting on response */
	request = osif_request_alloc(&req_params);
	if (!request) {
		osif_err("Request allocation failure");
		ret = -ENOMEM;
		goto end;
	}

	nan_set_ndp_peer_delete_ctx(psoc, osif_request_cookie(request));

	/* Wait for response */
	ret = osif_request_wait_for_response(request);
	if (ret) {
		osif_err("NAN peer params request timed out: %d", ret);
		goto req_cleanup;
	}

	osif_debug("NDI peer deleted successfully");

req_cleanup:
	osif_request_put(request);
	nan_set_ndp_peer_delete_ctx(psoc, NULL);

end:
	qdf_mem_free(params);
	return ret;
}
#endif /* WLAN_FEATURE_NAN && FEATURE_WLAN_SUPPORT_NAN_STANDARD_MODE */
#if defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE)
/**
 * os_if_nan_copy_filter_array() - Encode NAN filter array into a byte buffer
 * @src: Source filter array from cfg80211
 * @count: Number of filters
 * @dst: Output flat byte buffer (allocated here, caller must free)
 * @dst_len: Total byte length of the allocated buffer
 *
 * Each filter is encoded as [len (1 byte)][filter data (len bytes)].
 *
 * Return: 0 on success, -ENOMEM on failure
 */
static int
os_if_nan_copy_filter_array(struct cfg80211_nan_func_filter *src,
			    uint8_t count, uint8_t **dst, uint32_t *dst_len)
{
	uint8_t i;
	uint32_t total = 0;
	uint8_t *p;
	uint8_t *end;

	*dst = NULL;
	*dst_len = 0;

	if (!count)
		return 0;

	if (!src) {
		osif_err("NAN filter src is NULL with count %u", count);
		return -EINVAL;
	}

	for (i = 0; i < count; i++) {
		if (src[i].len && !src[i].filter) {
			osif_err("NAN filter[%u] has len %u but NULL data",
				 i, src[i].len);
			return -EINVAL;
		}
		total += 1 + src[i].len;
	}

	*dst = qdf_mem_malloc(total);
	if (!*dst)
		return -ENOMEM;

	p = *dst;
	end = p + total;
	for (i = 0; i < count; i++) {
		if (p + 1 + src[i].len > end) {
			osif_err("NAN filter[%u] exceeds allocated buffer", i);
			qdf_mem_free(*dst);
			*dst = NULL;
			return -EINVAL;
		}
		*p++ = src[i].len;
		if (src[i].len)
			qdf_mem_copy(p, src[i].filter, src[i].len);
		p += src[i].len;
	}
	*dst_len = total;
	return 0;
}

/**
 * os_if_nan_copy_func_params() - Copy cfg80211_nan_func
 * @nan_func: Source cfg80211_nan_func from kernel
 * @params: Destination nan_add_func_params
 *
 * Deep copies all parameters from kernel structure to driver structure,
 * including dynamic allocation of variable-length fields.
 *
 * Return: 0 on success, negative errno on failure
 */
static int os_if_nan_copy_func_params(struct cfg80211_nan_func *nan_func,
				      struct nan_add_func_params *params)
{
	int ret = 0;

	params->cookie = nan_func->cookie;
	qdf_mem_copy(params->service_id, nan_func->service_id,
		     NDP_SERVICE_ID_LEN);
	params->instance_id = nan_func->instance_id;
	params->ttl = nan_func->ttl;

	switch (nan_func->type) {
	case NL80211_NAN_FUNC_PUBLISH:
		params->type = NAN_FUNC_TYPE_PUBLISH;
		break;
	case NL80211_NAN_FUNC_SUBSCRIBE:
		params->type = NAN_FUNC_TYPE_SUBSCRIBE;
		break;
	case NL80211_NAN_FUNC_FOLLOW_UP:
		params->type = NAN_FUNC_TYPE_FOLLOW_UP;
		break;
	default:
		osif_err("Invalid function type: %d", nan_func->type);
		return -EINVAL;
	}

	params->publish_type = 0;
	if (params->type == NAN_FUNC_TYPE_PUBLISH) {
		switch (nan_func->publish_type) {
		case NL80211_NAN_SOLICITED_PUBLISH:
			params->publish_type = NAN_FUNC_PUBLISH_TYPE_SOLICITED;
			break;
		case NL80211_NAN_UNSOLICITED_PUBLISH:
			params->publish_type = NAN_FUNC_PUBLISH_TYPE_UNSOLICITED;
			break;
		case NL80211_NAN_SOLICITED_PUBLISH | NL80211_NAN_UNSOLICITED_PUBLISH:
			params->publish_type =
					NAN_FUNC_PUBLISH_TYPE_UNSOLICITED_SOLICITED;
			break;
		default:
			osif_err("Invalid publish_type bitmask: %u",
				 nan_func->publish_type);
			return -EINVAL;
		}
	}

	params->close_range = nan_func->close_range;
	params->publish_bcast = nan_func->publish_bcast;

	/* Copy subscribe parameters */
	params->subscribe_active = nan_func->subscribe_active;

	/* Copy follow-up parameters */
	params->followup_id = nan_func->followup_id;
	params->followup_reqid = nan_func->followup_reqid;
	qdf_mem_copy(params->followup_dest.bytes, nan_func->followup_dest.addr,
		     QDF_MAC_ADDR_SIZE);

	/* Copy service specific info */
	if (nan_func->serv_spec_info_len > 0) {
		params->serv_spec_info =
			qdf_mem_malloc(nan_func->serv_spec_info_len);
		if (!params->serv_spec_info) {
			ret = -ENOMEM;
			goto cleanup;
		}
		qdf_mem_copy(params->serv_spec_info, nan_func->serv_spec_info,
			     nan_func->serv_spec_info_len);
		params->serv_spec_info_len = nan_func->serv_spec_info_len;
	}

	/* Copy SRF parameters */
	params->srf_include = nan_func->srf_include;
	params->srf_bf_idx = nan_func->srf_bf_idx;

	if (nan_func->srf_bf_len > 0) {
		params->srf_bf = qdf_mem_malloc(nan_func->srf_bf_len);
		if (!params->srf_bf) {
			ret = -ENOMEM;
			goto cleanup;
		}
		qdf_mem_copy(params->srf_bf, nan_func->srf_bf,
			     nan_func->srf_bf_len);
		params->srf_bf_len = nan_func->srf_bf_len;
	}

	if (nan_func->srf_num_macs > 0) {
		if (nan_func->srf_num_macs > U8_MAX) {
			osif_err("srf_num_macs %d out of driver range [0, 255]",
				 nan_func->srf_num_macs);
			ret = -EINVAL;
			goto cleanup;
		}
		params->srf_macs = qdf_mem_malloc
					(nan_func->srf_num_macs * QDF_MAC_ADDR_SIZE);
		if (!params->srf_macs) {
			ret = -ENOMEM;
			goto cleanup;
		}
		qdf_mem_copy(params->srf_macs, nan_func->srf_macs,
			     nan_func->srf_num_macs * QDF_MAC_ADDR_SIZE);
		params->srf_num_macs = (uint8_t)nan_func->srf_num_macs;
	}

	/* Copy RX filters array */
	ret = os_if_nan_copy_filter_array(nan_func->rx_filters,
					  nan_func->num_rx_filters,
					  &params->rx_filters,
					  &params->rx_filters_len);
	if (ret)
		goto cleanup;

	/* Copy TX filters array */
	ret = os_if_nan_copy_filter_array(nan_func->tx_filters,
					  nan_func->num_tx_filters,
					  &params->tx_filters,
					  &params->tx_filters_len);
	if (ret)
		goto cleanup;

	params->pairing_cache = nan_func->pairing_cache;
	params->pairing_verify = nan_func->pairing_verify;
	params->pairing_setup = nan_func->pairing_setup;
	params->sdea_ctrl = nan_func->sdea_ctrl;
	params->gtk_required = !!(nan_func->sdea_ctrl & BIT(10));
	params->pairing_bootstrap_methods = nan_func->pairing_bootstrap_methods;

	/* Copy ND-PMK if set */
	params->nd_pmk_set = nan_func->nd_pmk_set;
	if (nan_func->nd_pmk_set)
		qdf_mem_copy(params->nd_pmk, nan_func->nd_pmk, NDP_PMK_LEN);

	/* Copy cipher suites array */
	if (nan_func->num_cipher_suites > 0) {
		uint8_t num_cipher_suites = nan_func->num_cipher_suites;

		params->cipher_suites =
			qdf_mem_malloc(num_cipher_suites * sizeof(uint32_t));
		if (!params->cipher_suites) {
			ret = -ENOMEM;
			goto cleanup;
		}

		qdf_mem_copy(params->cipher_suites, nan_func->cipher_suites,
			     nan_func->num_cipher_suites * sizeof(uint32_t));
		params->num_cipher_suites = nan_func->num_cipher_suites;
	}

	return 0;

cleanup:
	nan_free_func_params(params);
	return ret;
}

/**
 * os_if_nan_add_func() - Add a NAN discovery service function
 * @psoc: Pointer to PSOC object
 * @vdev_id: VDEV ID of the NAN discovery interface
 * @nan_func: NAN function configuration from cfg80211 layer
 *
 * Deep-copies all kernel NAN function parameters into driver-internal
 * structures, posts an asynchronous add-function request to the NAN
 * scheduler, and blocks until a firmware acknowledgment is received
 * or the request times out.
 *
 * Return: 0 on success, negative errno on failure
 */
int os_if_nan_add_func(struct wlan_objmgr_psoc *psoc, uint8_t vdev_id,
		       struct cfg80211_nan_func *nan_func)
{
	struct nan_add_func_params params = {0};
	struct osif_request *request = NULL;
	struct nan_psoc_priv_obj *psoc_obj = NULL;
	struct nan_vdev_priv_obj *vdev_nan_obj;
	struct wlan_objmgr_vdev *vdev;
	int ret;
	QDF_STATUS status;

	if (!psoc) {
		osif_err("psoc is NULL");
		return -EINVAL;
	}

	ret = os_if_nan_copy_func_params(nan_func, &params);
	if (ret) {
		osif_err("Failed to copy parameters: %d", ret);
		return ret;
	}

	params.vdev_id = vdev_id;

	static const struct osif_request_params request_params = {
		.priv_size = 0,
		.timeout_ms = NAN_SER_CMD_TIMEOUT,
	};

	/* Allocate osif_request for blocking wait */
	request = osif_request_alloc(&request_params);
	if (!request) {
		osif_err("Failed to allocate osif_request");
		ret = -ENOMEM;
		goto cleanup;
	}

	psoc_obj = nan_get_psoc_priv_obj(psoc);
	if (!psoc_obj) {
		osif_err("psoc_nan_obj is null");
		ret = -EINVAL;
		goto cleanup;
	}

	psoc_obj->nan_add_func_req_ctx = osif_request_cookie(request);

	status = nan_discovery_add_func_req(psoc, &params);
	if (QDF_IS_STATUS_ERROR(status)) {
		osif_err("Failed to send add func request: %d", status);
		ret = -EINVAL;
		goto cleanup;
	}

	ret = osif_request_wait_for_response(request);
	if (ret) {
		osif_err("Wait for response failed: %d", ret);
		ret = -EINVAL;
		goto cleanup;
	}

	vdev = wlan_objmgr_get_vdev_by_id_from_psoc(psoc, vdev_id, WLAN_NAN_ID);
	if (!vdev) {
		osif_err("vdev is NULL for vdev_id %u", vdev_id);
		ret = -EINVAL;
		goto cleanup;
	}

	vdev_nan_obj = nan_get_vdev_priv_obj(vdev);
	if (!vdev_nan_obj) {
		osif_err("vdev nan priv obj is NULL for vdev_id %u",
			 vdev_id);
		wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);
		ret = -EINVAL;
		goto cleanup;
	}

	nan_func->instance_id = vdev_nan_obj->nan_disc_func_instance_id;

	qdf_spin_lock_bh(&vdev_nan_obj->lock);
	vdev_nan_obj->nan_disc_func_cookie = nan_func->cookie;
	qdf_spin_unlock_bh(&vdev_nan_obj->lock);

	wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);

cleanup:
	if (request)
		osif_request_put(request);
	if (psoc_obj)
		psoc_obj->nan_add_func_req_ctx = NULL;
	qdf_mem_zero(params.nd_pmk, NDP_PMK_LEN);
	nan_free_func_params(&params);
	return ret;
}

int os_if_nan_del_func(struct wlan_objmgr_psoc *psoc, uint8_t vdev_id,
		       u64 cookie)
{
	struct nan_del_func_params params = {0};
	struct osif_request *request;
	struct nan_psoc_priv_obj *psoc_obj;
	struct nan_vdev_priv_obj *vdev_nan_obj;
	struct wlan_objmgr_vdev *vdev;
	QDF_STATUS status;
	int ret;

	static const struct osif_request_params request_params = {
		.priv_size = 0,
		.timeout_ms = NAN_SER_CMD_TIMEOUT,
	};

	if (!psoc) {
		osif_err("psoc is NULL");
		return -EINVAL;
	}

	psoc_obj = nan_get_psoc_priv_obj(psoc);
	if (!psoc_obj) {
		osif_err("psoc_nan_obj is null");
		return -EINVAL;
	}

	request = osif_request_alloc(&request_params);
	if (!request) {
		osif_err("Failed to allocate osif_request");
		return -ENOMEM;
	}

	params.psoc = psoc;
	params.vdev_id = vdev_id;
	params.cookie = cookie;

	vdev = wlan_objmgr_get_vdev_by_id_from_psoc(psoc, vdev_id,
						    WLAN_NAN_ID);
	if (!vdev) {
		osif_err("vdev is NULL for vdev_id %u", vdev_id);
		ret = -EINVAL;
		goto cleanup;
	}

	vdev_nan_obj = nan_get_vdev_priv_obj(vdev);
	if (!vdev_nan_obj) {
		osif_err("vdev nan priv obj NULL for vdev_id %u", vdev_id);
		ret = -EINVAL;
		wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);
		goto cleanup;
	}

	params.instance_id = vdev_nan_obj->nan_disc_func_instance_id;
	wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);

	psoc_obj->nan_del_func_req_ctx = osif_request_cookie(request);

	status = nan_discovery_del_func_req(psoc, &params);
	if (QDF_IS_STATUS_ERROR(status)) {
		osif_err("Failed to send del func request: %d", status);
		ret = qdf_status_to_os_return(status);
		goto cleanup;
	}

	osif_debug("NAN del_func: vdev_id=%u cookie=0x%llx instance_id=%u",
		   params.vdev_id, params.cookie, params.instance_id);

	ret = osif_request_wait_for_response(request);
	if (ret)
		osif_err("Wait for response failed: %d", ret);

cleanup:
	osif_request_put(request);
	psoc_obj->nan_del_func_req_ctx = NULL;
	return ret;
}
#endif /* FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE */

#ifdef WLAN_CHIPSET_STATS
void
os_if_cstats_log_ndp_initiator_req_evt(struct nan_datapath_initiator_req *req)
{
	struct cstats_nan_ndp_initiator_req stat = {0};
	struct wlan_objmgr_vdev *vdev;

	vdev = req->vdev;

	stat.cmn.hdr.evt_id = WLAN_CHIPSET_STATS_NAN_NDP_INITIATOR_REQ_EVENT_ID;
	stat.cmn.hdr.length = sizeof(struct cstats_nan_ndp_initiator_req) -
			      sizeof(struct cstats_hdr);
	stat.cmn.opmode = wlan_vdev_mlme_get_opmode(vdev);
	stat.cmn.vdev_id = wlan_vdev_get_id(vdev);
	stat.cmn.timestamp_us = qdf_get_time_of_the_day_us();
	stat.cmn.time_tick = qdf_get_log_timestamp();

	stat.transaction_id = req->transaction_id;
	stat.channel = req->channel;
	stat.channel_cfg = req->channel_cfg;
	stat.service_instance_id = req->service_instance_id;
	CSTATS_MAC_COPY(stat.self_ndi_mac_addr, req->self_ndi_mac_addr.bytes);
	CSTATS_MAC_COPY(stat.peer_discovery_mac_addr,
			req->peer_discovery_mac_addr.bytes);

	wlan_cstats_host_stats(sizeof(struct cstats_nan_ndp_initiator_req),
			       &stat);
}

void
os_if_cstats_log_ndp_responder_req_evt(struct wlan_objmgr_vdev *vdev,
				       struct nan_datapath_responder_req *req)
{
	struct cstats_nan_ndp_responder_req stat = {0};

	stat.cmn.hdr.evt_id = WLAN_CHIPSET_STATS_NAN_NDP_RESPONDER_REQ_EVENT_ID;
	stat.cmn.hdr.length = sizeof(struct cstats_nan_ndp_responder_req) -
			      sizeof(struct cstats_hdr);
	stat.cmn.opmode = wlan_vdev_mlme_get_opmode(vdev);
	stat.cmn.vdev_id = wlan_vdev_get_id(vdev);
	stat.cmn.timestamp_us = qdf_get_time_of_the_day_us();
	stat.cmn.time_tick = qdf_get_log_timestamp();
	stat.transaction_id = req->transaction_id;
	stat.ndp_instance_id = req->ndp_instance_id;
	stat.ndp_rsp = req->ndp_rsp;
	stat.ncs_sk_type = req->ncs_sk_type;

	wlan_cstats_host_stats(sizeof(struct cstats_nan_ndp_responder_req),
			       &stat);
}

void os_if_cstats_log_ndp_end_req_evt(struct wlan_objmgr_vdev *vdev,
				      struct nan_datapath_end_req *rq)
{
	struct cstats_nan_ndp_end_req stat = {0};

	stat.cmn.hdr.evt_id = WLAN_CHIPSET_STATS_NAN_NDP_END_REQ_EVENT_ID;
	stat.cmn.hdr.length = sizeof(struct cstats_nan_ndp_end_req) -
			      sizeof(struct cstats_hdr);
	stat.cmn.opmode = wlan_vdev_mlme_get_opmode(vdev);
	stat.cmn.vdev_id = wlan_vdev_get_id(vdev);
	stat.cmn.timestamp_us = qdf_get_time_of_the_day_us();
	stat.cmn.time_tick = qdf_get_log_timestamp();
	stat.transaction_id = rq->transaction_id;
	stat.num_ndp_instances = rq->num_ndp_instances;

	wlan_cstats_host_stats(sizeof(struct cstats_nan_ndp_end_req), &stat);
}

void
os_if_cstats_log_ndp_initiator_resp_evt(struct wlan_objmgr_vdev *vdev,
					struct nan_datapath_initiator_rsp *rsp)
{
	struct cstats_nan_ndp_initiator_resp stat = {0};

	stat.cmn.hdr.evt_id = WLAN_CHIPSET_STATS_NAN_NDP_INITIATOR_RSP_EVENT_ID;
	stat.cmn.hdr.length = sizeof(struct cstats_nan_ndp_initiator_resp) -
			      sizeof(struct cstats_hdr);
	stat.cmn.opmode = wlan_vdev_mlme_get_opmode(vdev);
	stat.cmn.vdev_id = wlan_vdev_get_id(vdev);
	stat.cmn.timestamp_us = qdf_get_time_of_the_day_us();
	stat.cmn.time_tick = qdf_get_log_timestamp();
	stat.status = rsp->status;
	stat.reason = rsp->reason;
	stat.transaction_id = rsp->transaction_id;
	stat.service_instance_id = rsp->ndp_instance_id;

	wlan_cstats_host_stats(sizeof(struct cstats_nan_ndp_initiator_resp),
			       &stat);
}

void
os_if_cstats_log_ndp_responder_resp_evt(struct wlan_objmgr_vdev *vdev,
					struct nan_datapath_responder_rsp *rsp)
{
	struct cstats_nan_ndp_responder_resp stat = {0};

	stat.cmn.hdr.evt_id =
		WLAN_CHIPSET_STATS_NAN_NDP_RESPONDER_RESP_EVENT_ID;
	stat.cmn.hdr.length = sizeof(struct cstats_tdls_disc_req) -
			      sizeof(struct cstats_hdr);
	stat.cmn.opmode = wlan_vdev_mlme_get_opmode(vdev);
	stat.cmn.vdev_id = wlan_vdev_get_id(vdev);
	stat.cmn.timestamp_us = qdf_get_time_of_the_day_us();
	stat.cmn.time_tick = qdf_get_log_timestamp();
	stat.status = rsp->status;
	stat.reason = rsp->reason;
	stat.transaction_id = rsp->transaction_id;

	wlan_cstats_host_stats(sizeof(struct cstats_nan_ndp_responder_resp),
			       &stat);
}

void
os_if_cstats_log_ndp_indication_evt(struct wlan_objmgr_vdev *vdev,
				    struct nan_datapath_indication_event *evt)
{
	struct cstats_nan_ndp_ind stat = {0};

	stat.cmn.hdr.evt_id = WLAN_CHIPSET_STATS_NAN_NDP_INDICATION_EVENT_ID;
	stat.cmn.hdr.length = sizeof(struct cstats_nan_ndp_ind) -
			      sizeof(struct cstats_hdr);
	stat.cmn.opmode = wlan_vdev_mlme_get_opmode(vdev);
	stat.cmn.vdev_id = wlan_vdev_get_id(vdev);
	stat.cmn.timestamp_us = qdf_get_time_of_the_day_us();
	stat.cmn.time_tick = qdf_get_log_timestamp();
	stat.ndp_instance_id = evt->ndp_instance_id;
	stat.service_instance_id = evt->service_instance_id;
	CSTATS_MAC_COPY(stat.peer_mac, evt->peer_mac_addr.bytes);
	CSTATS_MAC_COPY(stat.peer_discovery_mac_addr,
			evt->peer_discovery_mac_addr.bytes);

	wlan_cstats_host_stats(sizeof(struct cstats_nan_ndp_ind), &stat);
}

void
os_if_cstats_log_ndp_confirm_evt(struct wlan_objmgr_vdev *vdev,
				 struct nan_datapath_confirm_event *nc)
{
	struct cstats_nan_ndp_confirm_ind stat = {0};

	stat.cmn.hdr.evt_id = WLAN_CHIPSET_STATS_NAN_NDP_CONFIRM_EVENT_ID;
	stat.cmn.hdr.length = sizeof(struct cstats_nan_ndp_confirm_ind) -
			      sizeof(struct cstats_hdr);
	stat.cmn.opmode = wlan_vdev_mlme_get_opmode(vdev);
	stat.cmn.vdev_id = wlan_vdev_get_id(vdev);
	stat.cmn.timestamp_us = qdf_get_time_of_the_day_us();
	stat.cmn.time_tick = qdf_get_log_timestamp();
	stat.instance_id = nc->ndp_instance_id;
	stat.rsp_code = nc->rsp_code;
	stat.reason_code = nc->reason_code;
	CSTATS_MAC_COPY(stat.peer_addr, nc->peer_ndi_mac_addr.bytes);

	wlan_cstats_host_stats(sizeof(struct cstats_nan_ndp_confirm_ind),
			       &stat);
}

void
os_if_cstats_log_ndp_end_rsp_evt(struct wlan_objmgr_vdev *vdev,
				 struct nan_datapath_end_rsp_event *rsp)
{
	struct cstats_nan_ndp_end_resp stat = {0};

	stat.cmn.hdr.evt_id = WLAN_CHIPSET_STATS_NAN_NDP_END_RESP_EVENT_ID;
	stat.cmn.hdr.length = sizeof(struct cstats_nan_ndp_end_resp) -
			      sizeof(struct cstats_hdr);
	stat.cmn.opmode = wlan_vdev_mlme_get_opmode(vdev);
	stat.cmn.vdev_id = wlan_vdev_get_id(vdev);
	stat.cmn.timestamp_us = qdf_get_time_of_the_day_us();
	stat.cmn.time_tick = qdf_get_log_timestamp();
	stat.status = rsp->status;
	stat.reason = rsp->reason;
	stat.transaction_id = rsp->transaction_id;

	wlan_cstats_host_stats(sizeof(struct cstats_nan_ndp_end_resp), &stat);
}

void
os_if_cstats_log_ndp_new_peer_evt(struct wlan_objmgr_vdev *vdev,
				  struct nan_datapath_peer_ind *peer_ind)
{
	struct cstats_nan_ndp_new_peer_ind stat = {0};

	stat.cmn.hdr.evt_id = WLAN_CHIPSET_STATS_NAN_NDP_NEW_PEER_EVENT_ID;
	stat.cmn.hdr.length = sizeof(struct cstats_nan_ndp_new_peer_ind) -
			      sizeof(struct cstats_hdr);
	stat.cmn.opmode = wlan_vdev_mlme_get_opmode(vdev);
	stat.cmn.vdev_id = wlan_vdev_get_id(vdev);
	stat.cmn.timestamp_us = qdf_get_time_of_the_day_us();
	stat.cmn.time_tick = qdf_get_log_timestamp();
	stat.sta_id = peer_ind->sta_id;
	CSTATS_MAC_COPY(stat.peer_mac, peer_ind->peer_mac_addr.bytes);

	wlan_cstats_host_stats(sizeof(struct cstats_nan_ndp_new_peer_ind),
			       &stat);
}

void
os_if_cstats_log_ndi_delete_resp_evt(struct wlan_objmgr_vdev *vdev,
				     struct nan_datapath_inf_delete_rsp *rsp)
{
	struct cstats_nan_ndi_delete_resp stat = {0};

	stat.cmn.hdr.evt_id = WLAN_CHIPSET_STATS_NAN_NDI_DELETE_RESP_EVENT_ID;
	stat.cmn.hdr.length = sizeof(struct cstats_nan_ndi_delete_resp) -
			      sizeof(struct cstats_hdr);
	stat.cmn.opmode = wlan_vdev_mlme_get_opmode(vdev);
	stat.cmn.vdev_id = wlan_vdev_get_id(vdev);
	stat.cmn.timestamp_us = qdf_get_time_of_the_day_us();
	stat.cmn.time_tick = qdf_get_log_timestamp();

	stat.status = rsp->status;
	stat.reason = rsp->reason;
	stat.transaction_id = ucfg_nan_get_ndp_delete_transaction_id(vdev);

	wlan_cstats_host_stats(sizeof(struct cstats_nan_ndi_delete_resp),
			       &stat);
}

void os_if_cstats_log_nan_disc_enable_req_evt(uint8_t vdev_id,
					      struct nan_enable_req *nan_req)
{
	struct cstats_nan_disc_enable stat = {0};
	struct wlan_objmgr_vdev *vdev;

	vdev = wlan_objmgr_get_vdev_by_id_from_pdev(nan_req->pdev,
						    vdev_id, WLAN_NAN_ID);
	if (!vdev) {
		osif_err("vdev is null");
		return;
	}

	stat.cmn.hdr.evt_id =
		WLAN_CHIPSET_STATS_NAN_DISCOVERY_ENABLE_REQ_EVENT_ID;
	stat.cmn.hdr.length =
			sizeof(struct cstats_nan_disc_enable) -
			sizeof(struct cstats_hdr);
	stat.cmn.opmode = wlan_vdev_mlme_get_opmode(vdev);
	stat.cmn.vdev_id = wlan_vdev_get_id(vdev);
	stat.cmn.timestamp_us = qdf_get_time_of_the_day_us();
	stat.cmn.time_tick = qdf_get_log_timestamp();
	stat.social_chan_2g_freq = nan_req->social_chan_2g_freq;
	stat.social_chan_5g_freq = nan_req->social_chan_5g_freq;
	stat.rtt_cap = nan_req->params.rtt_cap;
	stat.disable_6g_nan = nan_req->params.disable_6g_nan;

	wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);

	wlan_cstats_host_stats(sizeof(struct cstats_nan_disc_enable), &stat);
}

void
os_if_cstats_log_disable_nan_disc_evt(struct wlan_objmgr_pdev *pdev,
				      uint8_t vdev_id)
{
	struct cstats_nan_disc_disable_req stat = {0};
	struct wlan_objmgr_vdev *vdev = NULL;

	vdev = wlan_objmgr_get_vdev_by_id_from_pdev(pdev, vdev_id, WLAN_NAN_ID);
	if (!vdev) {
		osif_err("vdev is null");
		return;
	}

	stat.cmn.hdr.evt_id =
		WLAN_CHIPSET_STATS_NAN_DISCOVERY_DISABLE_REQ_EVENT_ID;
	stat.cmn.hdr.length = sizeof(struct cstats_nan_disc_disable_req) -
			  sizeof(struct cstats_hdr);
	stat.cmn.opmode = wlan_vdev_mlme_get_opmode(vdev);
	stat.cmn.vdev_id = wlan_vdev_get_id(vdev);
	stat.cmn.timestamp_us = qdf_get_time_of_the_day_us();
	stat.cmn.time_tick = qdf_get_log_timestamp();

	stat.disable_2g_discovery = 1;
	stat.disable_5g_discovery = 1;

	wlan_objmgr_vdev_release_ref(vdev, WLAN_NAN_ID);

	wlan_cstats_host_stats(sizeof(struct cstats_nan_disc_disable_req),
			       &stat);
}
#endif /* WLAN_CHIPSET_STATS */

#if defined(FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE) && defined(WLAN_FEATURE_NAN)
/**
 * os_if_nan_followup_fill_match_params() - Fill cfg80211_nan_match_params
 *     from a parsed NAN Follow-up indication
 * @attrs:  Parsed follow-up attributes (output of nan_followup_parse_tlvs())
 * @match:  Kernel match params struct to populate
 * @csid_buf: Caller-provided single-element u32 buffer for cipher_suites.
 *            Must remain valid for the duration of the cfg80211_nan_match()
 *            call.  Pass a local variable on the same stack frame.
 *
 * Maps every field of nan_followup_attrs onto the corresponding
 * cfg80211_nan_match_params member.  Fields that cannot be derived from the
 * follow-up firmware event are documented with TODO comments.
 *
 * Mandatory fields (inst_id, peer_inst_id, cookie) cannot be populated here
 * because they require a look-up in the NAN function registry using
 * match_handle.  The caller must fill them before calling cfg80211_nan_match().
 *
 * Return: none
 */
void os_if_nan_followup_fill_match_params(
		const struct nan_followup_attrs *attrs,
		struct cfg80211_nan_match_params *match,
		u32 *csid_buf)
{
	match->type = NL80211_NAN_FUNC_FOLLOW_UP;

	/* ----------------------------------------------------------------
	 * TODO: inst_id — local NAN function instance ID.
	 * Must be resolved by the caller: look up attrs->match_handle in
	 * the NAN function registry to find the local cfg80211_nan_func,
	 * then set match->inst_id = func->instance_id.
	 * ----------------------------------------------------------------
	 */
	match->inst_id = 0;

	/* ----------------------------------------------------------------
	 * TODO: peer_inst_id — remote peer's NAN function instance ID.
	 * The follow-up firmware event (NAN_MSG_ID_FOLLOWUP_IND) does not
	 * carry a dedicated peer-instance-ID TLV.  The value must be
	 * obtained from a higher-layer tracking table (keyed by match_handle
	 * or peer NMI) that was populated when the original match indication
	 * was received.
	 * ----------------------------------------------------------------
	 */
	match->peer_inst_id = 0;

	/* addr — peer NMI; available from NAN_TLV_TYPE_MAC_ADDRESS */
	match->addr = attrs->has_peer_addr ? attrs->peer_addr.bytes : NULL;

	/* ----------------------------------------------------------------
	 * TODO: cookie — the 64-bit cfg80211 cookie assigned when the local
	 * NAN function was added (cfg80211_nan_func.cookie).  Must be looked
	 * up by the caller using inst_id once that field has been resolved.
	 * ----------------------------------------------------------------
	 */
	match->cookie = 0;

	/* info / info_len — Service Specific Info (SSI) */
	if (attrs->has_ssi) {
		match->info     = attrs->ssi;
		match->info_len = attrs->ssi_len;
	}

	/* extra_info / extra_info_len — Extended SSI */
	if (attrs->has_ext_ssi) {
		match->extra_info     = attrs->ext_ssi;
		match->extra_info_len = attrs->ext_ssi_len;
	}

	/* ----------------------------------------------------------------
	 * TODO: ies / ies_len — additional IEs from the peer's SDF.
	 * The follow-up firmware event does not carry a raw IEs TLV; the
	 * firmware parses the frame and delivers individual fields instead.
	 * Leave zeroed.
	 * ----------------------------------------------------------------
	 */

	/* sdea_ctrl — lower 16 OTA bits of tNanSdeaCtrlParamsTlv */
	if (attrs->has_sdea)
		match->sdea_ctrl = attrs->sdea_ctrl;

	/* ----------------------------------------------------------------
	 * TODO: data_path — SDEA bit 2 (data_path_required). Not yet exposed
	 * by struct cfg80211_nan_match_params in the current kernel; wire up
	 * once upstream cfg80211 adds the field.
	 * ----------------------------------------------------------------
	 */

	/* ----------------------------------------------------------------
	 * TODO: gtk_required — GTK protection required (security_required).
	 * tNanSdeaCtrlParamsTlv exposes security_required at bit 6 of the
	 * OTA sdea_ctrl word, but gtk_required in cfg80211 has a narrower
	 * meaning (GTK key protection for group data), which requires a
	 * dedicated pairing-config TLV or firmware extension to determine.
	 * Also not yet exposed by struct cfg80211_nan_match_params in the
	 * current kernel; wire up once upstream cfg80211 adds the field.
	 * ----------------------------------------------------------------
	 */

	/* bootstrap_methods — Pairing Bootstrapping Method bitmap from NPBA */
	if (attrs->has_npba)
		match->bootstrap_methods = attrs->npba.pbm;

	/* pairing_setup / pairing_cache from NAN_TLV_TYPE_PAIRING_MATCH_PARAMS */
	if (attrs->has_pairing_params) {
		match->pairing_setup = attrs->pairing_setup;
		match->pairing_cache = attrs->pairing_cache;
	}

	/* ----------------------------------------------------------------
	 * TODO: pairing_verify — peer's NAN pairing re-verification support.
	 * tNanPairingParamsMatchTlv only exposes pairing_setup_required and
	 * npk_nik_caching_required; the re-verification capability is not
	 * signalled in the follow-up firmware event.  Leave false.
	 * ----------------------------------------------------------------
	 */
	match->pairing_verify = false;

	/* cipher_suites / num_cipher_suites from NAN_TLV_TYPE_NAN_CSID_EXT */
	if (attrs->has_csid && csid_buf) {
		*csid_buf              = attrs->csid;
		match->cipher_suites   = csid_buf;
		match->num_cipher_suites = 1;
	}

	/* rssi / rssi_valid from NAN_TLV_TYPE_RECEIVED_RSSI_VALUE */
	if (attrs->has_rssi) {
		match->rssi       = (s32)attrs->rssi;
		match->rssi_valid = true;
	}
}
#endif /* FEATURE_WLAN_SUPPORT_NAN_OFFLOAD_MODE && WLAN_FEATURE_NAN */
