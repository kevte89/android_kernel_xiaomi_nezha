#ifndef _MCA_COMMON_MCA_ADSP_GLINK_H_
#define _MCA_COMMON_MCA_ADSP_GLINK_H_

#include <linux/types.h>

enum mca_adsp_prop_id {
	ADSP_PROP_ID_DC_INPUT_CURR_LIMIT = 0,
};

struct mca_adsp_call_back {
	void (*glink_down_cb)(void *priv);
	void (*sync_data_cb)(void *priv);
	void (*notify_cb)(int prop_id, void *data, int len, void *priv);
};

int mca_adsp_glink_write_prop(unsigned int prop_id, void *value, int size);
int mca_adsp_glink_read_prop(unsigned int prop_id, void *value, int size);
int mca_adsp_glink_resister_ops(struct mca_adsp_call_back *ops, void *priv);

int mca_adsp_glink_qbg_write_prop(unsigned int prop_id, void *value, int size);
int mca_adsp_glink_qbg_read_prop(unsigned int prop_id, void *value, int size);
int mca_adsp_glink_qbg_resister_ops(struct mca_adsp_call_back *ops, void *priv);

#endif /* _MCA_COMMON_MCA_ADSP_GLINK_H_ */
