// SPDX-License-Identifier: GPL-2.0-or-later
#include <obs-module.h>
#include <graphics/vec2.h>

struct fsr1_data {
	obs_source_t *src;
	gs_effect_t *fx;
	gs_texrender_t *intermediate;
	uint32_t input_width, input_height, output_width, output_height, target_height;
	float sharpness;
};
static const char *name(void *p)
{
	UNUSED_PARAMETER(p);
	return obs_module_text("FSR1");
}

static void defaults(obs_data_t *s)
{
	obs_data_set_default_int(s, "height", 0);
	obs_data_set_default_int(s, "sharp", 60);
}

static obs_properties_t *props(void *p)
{
	UNUSED_PARAMETER(p);
	obs_properties_t *v = obs_properties_create();
	obs_property_t *l = obs_properties_add_list(v, "height", obs_module_text("FSR1.Height"), OBS_COMBO_TYPE_LIST,
						    OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(l, obs_module_text("FSR1.Canvas"), 0);
	obs_property_list_add_int(l, "1440p", 1440);
	obs_property_list_add_int(l, obs_module_text("FSR1.4K"), 2160);
	obs_properties_add_int_slider(v, "sharp", obs_module_text("FSR1.Sharpness"), 0, 100, 1);
	return v;
}

static void update(void *p, obs_data_t *s)
{
	struct fsr1_data *filter = p;
	int h = (int)obs_data_get_int(s, "height");
	filter->target_height = h == 1440 || h == 2160 ? h : 0;
	filter->sharpness = (float)obs_data_get_int(s, "sharp") / 100.f;
}

static enum gs_color_space fsr_space(void *data, size_t count, const enum gs_color_space *spaces)
{
	struct fsr1_data *filter = data;
	obs_source_t *target = obs_filter_get_target(filter->src);
	/* EASU and RCAS output encoded SDR. Let OBS convert it for HDR canvases. */
	if (filter->input_height && filter->output_height > filter->input_height)
		return GS_CS_SRGB;
	return target ? obs_source_get_color_space(target, count, spaces) : GS_CS_SRGB;
}

static void tick(void *p, float dt)
{
	UNUSED_PARAMETER(dt);
	struct fsr1_data *filter = p;
	obs_source_t *t = obs_filter_get_target(filter->src);
	if (!t) {
		filter->output_width = filter->output_height = filter->input_width = filter->input_height = 0;
		return;
	}
	filter->output_width = filter->input_width = obs_source_get_base_width(t);
	filter->output_height = filter->input_height = obs_source_get_base_height(t);
	// The original EASU and RCAS passes operate on SDR RGBA.
	if (fsr_space(filter, 0, NULL) != GS_CS_SRGB)
		return;
	struct obs_video_info vi;
	uint32_t h = filter->target_height;
	if (!h && obs_get_video_info(&vi))
		h = vi.base_height;
	if (filter->input_height && filter->input_width && h > filter->input_height) {
		uint64_t w = ((uint64_t)filter->input_width * h + filter->input_height / 2) / filter->input_height;
		if (w && w <= 8192 && h <= 8192) {
			filter->output_width = (uint32_t)w;
			filter->output_height = h;
		}
	}
}

static uint32_t width(void *p)
{
	return ((struct fsr1_data *)p)->output_width;
}

static uint32_t height(void *p)
{
	return ((struct fsr1_data *)p)->output_height;
}

static void destroy(void *p)
{
	struct fsr1_data *filter = p;
	obs_enter_graphics();
	gs_texrender_destroy(filter->intermediate);
	gs_effect_destroy(filter->fx);
	obs_leave_graphics();
	bfree(filter);
}

static void *create(obs_data_t *s, obs_source_t *src)
{
	struct fsr1_data *filter = bzalloc(sizeof(*filter));
	filter->src = src;
	char *path = obs_module_file("fsr1.effect");
	obs_enter_graphics();
	filter->fx = path ? gs_effect_create_from_file(path, NULL) : NULL;
	filter->intermediate = gs_texrender_create(GS_RGBA, GS_ZS_NONE);
	obs_leave_graphics();
	bfree(path);
	if (!filter->fx || !filter->intermediate) {
		destroy(filter);
		return NULL;
	}
	update(filter, s);
	return filter;
}

static void render(void *p, gs_effect_t *unused)
{
	UNUSED_PARAMETER(unused);
	struct fsr1_data *filter = p;
	if (!filter->input_width || !filter->input_height || filter->output_height == filter->input_height) {
		obs_source_skip_video_filter(filter->src);
		return;
	}
	if (!obs_source_process_filter_begin(filter->src, GS_RGBA, OBS_NO_DIRECT_RENDERING))
		return;
	gs_effect_t *fx = filter->fx;
	struct vec2 in, out;
	vec2_set(&in, (float)filter->input_width, (float)filter->input_height);
	vec2_set(&out, 1.f / filter->output_width, 1.f / filter->output_height);
	gs_effect_set_vec2(gs_effect_get_param_by_name(fx, "sizeIn"), &in);
	gs_texrender_reset(filter->intermediate);
	if (filter->sharpness <= 0 ||
	    !gs_texrender_begin(filter->intermediate, filter->output_width, filter->output_height)) {
		obs_source_process_filter_end(filter->src, fx, filter->output_width, filter->output_height);
		return;
	}
	gs_blend_state_push();
	gs_blend_function(GS_BLEND_ONE, GS_BLEND_ZERO);
	gs_ortho(0, (float)filter->output_width, 0, (float)filter->output_height, -100, 100);
	obs_source_process_filter_end(filter->src, fx, filter->output_width, filter->output_height);
	gs_texrender_end(filter->intermediate);
	gs_blend_state_pop();
	bool prev = gs_framebuffer_srgb_enabled();
	gs_enable_framebuffer_srgb(false);
	gs_effect_set_texture(gs_effect_get_param_by_name(fx, "image"), gs_texrender_get_texture(filter->intermediate));
	gs_effect_set_vec2(gs_effect_get_param_by_name(fx, "stepOut"), &out);
	gs_effect_set_float(gs_effect_get_param_by_name(fx, "strength"), filter->sharpness);
	while (gs_effect_loop(fx, "Sharp"))
		gs_draw_sprite(NULL, 0, filter->output_width, filter->output_height);
	gs_enable_framebuffer_srgb(prev);
}

struct obs_source_info fsr1_filter = {
	.id = "obs_fsr1_spatial",
	.type = OBS_SOURCE_TYPE_FILTER,
	.output_flags = OBS_SOURCE_VIDEO,
	.get_name = name,
	.create = create,
	.destroy = destroy,
	.get_width = width,
	.get_height = height,
	.get_defaults = defaults,
	.get_properties = props,
	.update = update,
	.video_tick = tick,
	.video_render = render,
	.video_get_color_space = fsr_space,
};
