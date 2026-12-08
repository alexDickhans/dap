// SPDX-License-Identifier: GPL-2.0
/*
 * ES9038Q2M for DAP: RK3566 I2S master, DAC slave.
 * XI is MST8011AI-11-33E80.000000, 80.000000 MHz, on the audio board.
 *
 * After the register 64 read, probe clears register 1 auto_select
 * and sets register 14 bit 7 (datasheet v1.4). The rest of each
 * byte stays at the chip value. clk_gear and master_mode are not
 * written (TBD). Volume is registers 15 and 16: 0x00 is 0 dB,
 * 0.5 dB steps. The Volume control writes one code to both.
 * hw_params only checks the PCM shape and lets the SoC I2S block run.
 *
 * Board GPIOs that are not ES9038 pins:
 *   clk_en   MST8011 OE, active-high, owned by the mclk gate
 *   reset    ~{dac_en} wired straight to RESETB. The enable is
 *            active-high; this driver's reset-gpios flag is
 *            GPIO_ACTIVE_LOW because that means "assert reset".
 *   hp-en    active-high. TPS65131 ENP/ENN (R29 to GND), OPA1622
 *            EN, and SN74LVC1G11 pin B. Play drives it high.
 *   mute     ~{mute}, active-low, AND pin C. Low keeps Q1 off
 *            (GAQW212GS open). High closes it. R33 is 100k to GNDD.
 *   sel-iem  ADG1412 IN1 and IN3. High closes the 100 ohm shunt
 *            (-20.8 dB, series 1k). R26 is 100k to +3V3.
 *   sel-mid  ADG1412 IN2 and IN4. High closes the 499 ohm shunt
 *            (-9.6 dB). R25 is 100k to +3V3. Both open is 0 dB.
 *   fault-clr U11 CLK. D and ~{PRE} are +3V3. R54 holds CLK
 *            low. One rising edge after hp_en sets Q (AND pin A).
 */
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/regmap.h>
#include <sound/pcm.h>
#include <sound/pcm_params.h>
#include <sound/soc.h>

#include "es9038q2m.h"

struct es9038q2m_priv {
	struct regmap *regmap;
	struct clk *mclk;
	struct gpio_desc *reset;
	struct gpio_desc *hp_en;
	struct gpio_desc *mute;
	struct gpio_desc *sel_iem;
	struct gpio_desc *sel_mid;
	struct gpio_desc *fault_clr;
	unsigned int status64;
	bool hp_on;
	bool playing;
	bool mute_level;
	bool sel_iem_level;
	bool sel_mid_level;
};

static void es9038q2m_quiesce(void *data)
{
	struct es9038q2m_priv *priv = data;

	/* ~{mute} asserted, selects low, then hp_en low. */
	if (priv->mute)
		gpiod_set_value_cansleep(priv->mute, 1);
	if (priv->sel_iem)
		gpiod_set_value_cansleep(priv->sel_iem, 0);
	if (priv->sel_mid)
		gpiod_set_value_cansleep(priv->sel_mid, 0);
	if (priv->hp_en)
		gpiod_set_value_cansleep(priv->hp_en, 0);
	if (priv->reset)
		gpiod_set_value_cansleep(priv->reset, 1);
	clk_disable_unprepare(priv->mclk);
}

static int es9038q2m_set_fmt(struct snd_soc_dai *dai, unsigned int fmt)
{
	unsigned int provider = fmt & SND_SOC_DAIFMT_CLOCK_PROVIDER_MASK;
	unsigned int format = fmt & SND_SOC_DAIFMT_FORMAT_MASK;

	/* Codec consumes BCLK and WS. CBC_CFC is the 6.12 name. */
	if (provider != SND_SOC_DAIFMT_CBC_CFC)
		return -EINVAL;
	if (format != SND_SOC_DAIFMT_I2S)
		return -EINVAL;

	return 0;
}

static int es9038q2m_hw_params(struct snd_pcm_substream *substream,
			       struct snd_pcm_hw_params *params,
			       struct snd_soc_dai *dai __maybe_unused)
{
	if (substream->stream != SNDRV_PCM_STREAM_PLAYBACK)
		return -EINVAL;

	switch (params_rate(params)) {
	case 48000:
	case 96000:
		break;
	default:
		/*
		 * 44.1 kHz is not accepted. i2s1_8ch takes MCLK from
		 * the CRU (MCLK_I2S1_8CH_TX). The in-tree node leaves
		 * CLK_I2S1_8CH_TX_SRC at 1188000000, which is not an
		 * integer multiple of 44100. Native 44.1 needs that
		 * CRU source retuned (the frac divider
		 * CLK_I2S1_8CH_TX_FRAC, or another parent that divides
		 * evenly). dap-play resamples to 48 kHz until then.
		 */
		return -EINVAL;
	}
	if (params_channels(params) != 2)
		return -EINVAL;

	switch (params_format(params)) {
	case SNDRV_PCM_FORMAT_S16_LE:
	case SNDRV_PCM_FORMAT_S24_LE:
	case SNDRV_PCM_FORMAT_S32_LE:
		break;
	default:
		return -EINVAL;
	}

	return 0;
}

/* hp_en, one CLK rise, then the selects, then ~{mute}. */
static void es9038q2m_path(struct es9038q2m_priv *priv, bool play)
{
	priv->playing = play;
	if (play) {
		if (priv->hp_en) {
			gpiod_set_value_cansleep(priv->hp_en, 1);
			priv->hp_on = true;
		}
		/*
		 * U11 D is +3V3. R54 holds CLK low, and nothing else
		 * sets Q. This rising edge is the set. Stop leaves it.
		 */
		if (priv->fault_clr)
			gpiod_set_value_cansleep(priv->fault_clr, 1);
		if (priv->sel_iem)
			gpiod_set_value_cansleep(priv->sel_iem, priv->sel_iem_level);
		if (priv->sel_mid)
			gpiod_set_value_cansleep(priv->sel_mid, priv->sel_mid_level);
		if (priv->mute)
			gpiod_set_value_cansleep(priv->mute, priv->mute_level);
		return;
	}

	if (priv->mute)
		gpiod_set_value_cansleep(priv->mute, 1);
	if (priv->sel_iem)
		gpiod_set_value_cansleep(priv->sel_iem, 0);
	if (priv->sel_mid)
		gpiod_set_value_cansleep(priv->sel_mid, 0);
	if (priv->hp_en) {
		gpiod_set_value_cansleep(priv->hp_en, 0);
		priv->hp_on = false;
	}
}

static int es9038q2m_mute_stream(struct snd_soc_dai *dai, int mute, int stream)
{
	struct es9038q2m_priv *priv = snd_soc_dai_get_drvdata(dai);

	if (stream != SNDRV_PCM_STREAM_PLAYBACK)
		return 0;
	es9038q2m_path(priv, !mute);
	return 0;
}

static const struct snd_soc_dai_ops es9038q2m_dai_ops = {
	.set_fmt = es9038q2m_set_fmt,
	.hw_params = es9038q2m_hw_params,
	.mute_stream = es9038q2m_mute_stream,
};

static struct snd_soc_dai_driver es9038q2m_dai = {
	.name = "es9038q2m-hifi",
	.playback = {
		.stream_name = "Playback",
		.channels_min = 2,
		.channels_max = 2,
		.rates = SNDRV_PCM_RATE_48000 | SNDRV_PCM_RATE_96000,
		.formats = SNDRV_PCM_FMTBIT_S16_LE |
			   SNDRV_PCM_FMTBIT_S24_LE |
			   SNDRV_PCM_FMTBIT_S32_LE,
	},
	.ops = &es9038q2m_dai_ops,
};

static int es9038q2m_hp_get(struct snd_kcontrol *kcontrol,
			    struct snd_ctl_elem_value *ucontrol)
{
	struct snd_soc_component *component = snd_kcontrol_chip(kcontrol);
	struct es9038q2m_priv *priv = snd_soc_component_get_drvdata(component);

	ucontrol->value.integer.value[0] = priv->hp_on;
	return 0;
}

static int es9038q2m_hp_put(struct snd_kcontrol *kcontrol,
			    struct snd_ctl_elem_value *ucontrol)
{
	struct snd_soc_component *component = snd_kcontrol_chip(kcontrol);
	struct es9038q2m_priv *priv = snd_soc_component_get_drvdata(component);
	bool on = !!ucontrol->value.integer.value[0];

	if (!priv->hp_en)
		return -ENODEV;
	if (priv->hp_on == on)
		return 0;
	gpiod_set_value_cansleep(priv->hp_en, on);
	priv->hp_on = on;
	return 1;
}

/*
 * Mute 1 asserts ~{mute} (wire low, GAQW212GS open).
 * SEL IEM / SEL MID 1 closes that ADG1412 shunt.
 * While stopped the pins stay in the stop state.
 */
static int es9038q2m_line_get(struct snd_kcontrol *kcontrol,
			      struct snd_ctl_elem_value *ucontrol)
{
	struct snd_soc_component *component = snd_kcontrol_chip(kcontrol);
	struct es9038q2m_priv *priv = snd_soc_component_get_drvdata(component);
	bool level;

	switch (kcontrol->private_value) {
	case 0:
		level = priv->mute_level;
		break;
	case 1:
		level = priv->sel_iem_level;
		break;
	case 2:
		level = priv->sel_mid_level;
		break;
	default:
		return -EINVAL;
	}
	ucontrol->value.integer.value[0] = level;
	return 0;
}

static int es9038q2m_line_put(struct snd_kcontrol *kcontrol,
			      struct snd_ctl_elem_value *ucontrol)
{
	struct snd_soc_component *component = snd_kcontrol_chip(kcontrol);
	struct es9038q2m_priv *priv = snd_soc_component_get_drvdata(component);
	struct gpio_desc *gpio;
	bool *level;
	bool on = !!ucontrol->value.integer.value[0];

	switch (kcontrol->private_value) {
	case 0:
		gpio = priv->mute;
		level = &priv->mute_level;
		break;
	case 1:
		gpio = priv->sel_iem;
		level = &priv->sel_iem_level;
		break;
	case 2:
		gpio = priv->sel_mid;
		level = &priv->sel_mid_level;
		break;
	default:
		return -EINVAL;
	}
	if (!gpio)
		return -ENODEV;
	if (*level == on)
		return 0;
	*level = on;
	if (priv->playing)
		gpiod_set_value_cansleep(gpio, on);
	return 1;
}

static int es9038q2m_status_info(struct snd_kcontrol *kcontrol,
				 struct snd_ctl_elem_info *uinfo)
{
	uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
	uinfo->count = 1;
	uinfo->value.integer.min = 0;
	uinfo->value.integer.max = 255;
	return 0;
}

static int es9038q2m_status_get(struct snd_kcontrol *kcontrol,
				struct snd_ctl_elem_value *ucontrol)
{
	struct snd_soc_component *component = snd_kcontrol_chip(kcontrol);
	struct es9038q2m_priv *priv = snd_soc_component_get_drvdata(component);

	ucontrol->value.integer.value[0] = priv->status64;
	return 0;
}

/*
 * Registers 15 (left) and 16 (right). Datasheet v1.4: 0x00 is 0 dB,
 * one code is 0.5 dB of attenuation, through 0xFF at -127.5 dB.
 * Both channels get the same code. dap-ui sends that code.
 */
static int es9038q2m_volume_info(struct snd_kcontrol *kcontrol __maybe_unused,
				 struct snd_ctl_elem_info *uinfo)
{
	uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
	uinfo->count = 1;
	uinfo->value.integer.min = 0;
	uinfo->value.integer.max = 255;
	return 0;
}

static int es9038q2m_volume_get(struct snd_kcontrol *kcontrol,
				struct snd_ctl_elem_value *ucontrol)
{
	struct snd_soc_component *component = snd_kcontrol_chip(kcontrol);
	struct es9038q2m_priv *priv = snd_soc_component_get_drvdata(component);
	unsigned int code;
	int ret;

	ret = regmap_read(priv->regmap, ES9038Q2M_REG_VOLUME1, &code);
	if (ret)
		return ret;
	ucontrol->value.integer.value[0] = code;
	return 0;
}

static int es9038q2m_volume_put(struct snd_kcontrol *kcontrol,
				struct snd_ctl_elem_value *ucontrol)
{
	struct snd_soc_component *component = snd_kcontrol_chip(kcontrol);
	struct es9038q2m_priv *priv = snd_soc_component_get_drvdata(component);
	unsigned int code = ucontrol->value.integer.value[0];
	unsigned int left, right;
	int ret;

	if (code > 255)
		return -EINVAL;
	ret = regmap_read(priv->regmap, ES9038Q2M_REG_VOLUME1, &left);
	if (ret)
		return ret;
	ret = regmap_read(priv->regmap, ES9038Q2M_REG_VOLUME2, &right);
	if (ret)
		return ret;
	if (left == code && right == code)
		return 0;

	ret = regmap_write(priv->regmap, ES9038Q2M_REG_VOLUME1, code);
	if (ret)
		return ret;
	ret = regmap_write(priv->regmap, ES9038Q2M_REG_VOLUME2, code);
	if (ret)
		return ret;
	return 1;
}

static const struct snd_kcontrol_new es9038q2m_controls[] = {
	{
		.iface = SNDRV_CTL_ELEM_IFACE_MIXER,
		.name = "Volume",
		.info = es9038q2m_volume_info,
		.get = es9038q2m_volume_get,
		.put = es9038q2m_volume_put,
	},
	{
		.iface = SNDRV_CTL_ELEM_IFACE_MIXER,
		.name = "Headphone Enable",
		.info = snd_ctl_boolean_mono_info,
		.get = es9038q2m_hp_get,
		.put = es9038q2m_hp_put,
	},
	{
		.iface = SNDRV_CTL_ELEM_IFACE_MIXER,
		.name = "Mute",
		.info = snd_ctl_boolean_mono_info,
		.get = es9038q2m_line_get,
		.put = es9038q2m_line_put,
		.private_value = 0,
	},
	{
		.iface = SNDRV_CTL_ELEM_IFACE_MIXER,
		.name = "SEL IEM",
		.info = snd_ctl_boolean_mono_info,
		.get = es9038q2m_line_get,
		.put = es9038q2m_line_put,
		.private_value = 1,
	},
	{
		.iface = SNDRV_CTL_ELEM_IFACE_MIXER,
		.name = "SEL MID",
		.info = snd_ctl_boolean_mono_info,
		.get = es9038q2m_line_get,
		.put = es9038q2m_line_put,
		.private_value = 2,
	},
	{
		.iface = SNDRV_CTL_ELEM_IFACE_MIXER,
		.name = "Register 64",
		.access = SNDRV_CTL_ELEM_ACCESS_READ |
			  SNDRV_CTL_ELEM_ACCESS_VOLATILE,
		.info = es9038q2m_status_info,
		.get = es9038q2m_status_get,
	},
};

static const struct snd_soc_component_driver es9038q2m_component = {
	.name = "es9038q2m",
	.controls = es9038q2m_controls,
	.num_controls = ARRAY_SIZE(es9038q2m_controls),
};

static const struct regmap_config es9038q2m_regmap = {
	.reg_bits = 8,
	.val_bits = 8,
	.max_register = ES9038Q2M_REG_DPLL + 3,
	.use_single_read = true,
	.use_single_write = true,
	.cache_type = REGCACHE_NONE,
};

/*
 * Datasheet v1.4 fields the audio board fixes. The written byte is
 * the chip's own value with one field changed.
 *
 * Register 1 [3:2] auto_select. Power-on 2'b11 hunts DSD, SPDIF, or
 * serial. The sheet wires I2S slave: BCLK to DATA_CLK, WS to DATA1,
 * SD to DATA2. 2'b00 uses input_select, which reset leaves at serial.
 * serial_length and serial_mode stay at the chip value.
 *
 * Register 14 [7] soft_start. Power-on 0 ramps the analog to ground.
 * soft_start_time is not on the sheet. Leave it.
 *
 * Not written:
 *   reg 0     clk_gear is already MCLK = XI. osc_drv TBD.
 *             Do not write mclk-fs into clk_gear.
 *   reg 10    master_mode and 128fs_mode power on at 0. 80 MHz is
 *             not 128*fs. lock_speed TBD.
 * Volume registers 15 and 16 are the Volume control, not probe.
 */
static int es9038q2m_program(struct es9038q2m_priv *priv)
{
	int ret;

	ret = regmap_update_bits(priv->regmap, ES9038Q2M_REG_INPUT,
				 0x0c, 0x00);
	if (ret)
		return ret;

	return regmap_update_bits(priv->regmap, ES9038Q2M_REG_SOFT_START,
				  0x80, 0x80);
}

static int es9038q2m_i2c_probe(struct i2c_client *client)
{
	struct device *dev = &client->dev;
	struct es9038q2m_priv *priv;
	unsigned int status;
	int ret;

	priv = devm_kzalloc(dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	priv->mclk = devm_clk_get(dev, "mclk");
	if (IS_ERR(priv->mclk))
		return dev_err_probe(dev, PTR_ERR(priv->mclk), "mclk\n");

	priv->reset = devm_gpiod_get_optional(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(priv->reset))
		return dev_err_probe(dev, PTR_ERR(priv->reset), "reset\n");

	priv->hp_en = devm_gpiod_get_optional(dev, "hp-en", GPIOD_OUT_LOW);
	if (IS_ERR(priv->hp_en))
		return dev_err_probe(dev, PTR_ERR(priv->hp_en), "hp-en\n");

	/* CLK low until the play path. R54 is 100k to GNDD. */
	priv->fault_clr = devm_gpiod_get_optional(dev, "fault-clr",
						  GPIOD_OUT_LOW);
	if (IS_ERR(priv->fault_clr))
		return dev_err_probe(dev, PTR_ERR(priv->fault_clr),
				     "fault-clr\n");

	/* ~{mute} asserted. Wire low, GAQW212GS open. */
	priv->mute = devm_gpiod_get_optional(dev, "mute", GPIOD_OUT_HIGH);
	if (IS_ERR(priv->mute))
		return dev_err_probe(dev, PTR_ERR(priv->mute), "mute\n");

	priv->sel_iem = devm_gpiod_get_optional(dev, "sel-iem", GPIOD_OUT_LOW);
	if (IS_ERR(priv->sel_iem))
		return dev_err_probe(dev, PTR_ERR(priv->sel_iem), "sel-iem\n");

	priv->sel_mid = devm_gpiod_get_optional(dev, "sel-mid", GPIOD_OUT_LOW);
	if (IS_ERR(priv->sel_mid))
		return dev_err_probe(dev, PTR_ERR(priv->sel_mid), "sel-mid\n");

	priv->regmap = devm_regmap_init_i2c(client, &es9038q2m_regmap);
	if (IS_ERR(priv->regmap))
		return PTR_ERR(priv->regmap);

	i2c_set_clientdata(client, priv);

	/*
	 * XI before releasing RESETB. Datasheet: hold RESETB low until
	 * supplies and XI have been stable for at least 1 ms.
	 * clk_en high turns the MST8011 on (active-high OE).
	 */
	ret = clk_prepare_enable(priv->mclk);
	if (ret)
		return ret;
	msleep(1);
	if (priv->reset) {
		gpiod_set_value_cansleep(priv->reset, 1);
		msleep(1);
		gpiod_set_value_cansleep(priv->reset, 0);
	}

	ret = regmap_read(priv->regmap, ES9038Q2M_REG_CHIP_STATUS, &status);
	if (ret) {
		dev_err(dev, "register 64 read failed (%d); check XI and RESETB\n",
			ret);
		if (priv->reset)
			gpiod_set_value_cansleep(priv->reset, 1);
		clk_disable_unprepare(priv->mclk);
		return ret;
	}
	priv->status64 = status;
	dev_info(dev, "register 64 raw 0x%02x (id match TBD)\n", status);

	ret = es9038q2m_program(priv);
	if (ret) {
		dev_err(dev, "DAC register program failed (%d)\n", ret);
		if (priv->reset)
			gpiod_set_value_cansleep(priv->reset, 1);
		clk_disable_unprepare(priv->mclk);
		return ret;
	}

	ret = devm_add_action_or_reset(dev, es9038q2m_quiesce, priv);
	if (ret)
		return ret;

	return devm_snd_soc_register_component(dev, &es9038q2m_component,
					       &es9038q2m_dai, 1);
}

static const struct of_device_id es9038q2m_of_match[] = {
	{ .compatible = "ess,es9038q2m" },
	{ }
};
MODULE_DEVICE_TABLE(of, es9038q2m_of_match);

static const struct i2c_device_id es9038q2m_i2c_id[] = {
	{ "es9038q2m", 0 },
	{ }
};
MODULE_DEVICE_TABLE(i2c, es9038q2m_i2c_id);

static struct i2c_driver es9038q2m_i2c_driver = {
	.driver = {
		.name = "es9038q2m",
		.of_match_table = es9038q2m_of_match,
	},
	.probe = es9038q2m_i2c_probe,
	.id_table = es9038q2m_i2c_id,
};
module_i2c_driver(es9038q2m_i2c_driver);

MODULE_DESCRIPTION("ES9038Q2M I2S slave (DAP)");
MODULE_LICENSE("GPL");
