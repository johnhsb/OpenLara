R"====(
#define MAX_LIGHTS			4
#define MAX_CONTACTS		15
#define WATER_FOG_DIST		(1.0 / (6.0 * 1024.0))
#define WATER_COLOR_DIST	(1.0 / (2.0 * 1024.0))
#define WATER_CAUSTICS_DIST	(1.0 / (2.0 * 1024.0))
#define UNDERWATER_COLOR	vec3(0.6, 0.9, 0.9)

#define SHADOW_NORMAL_BIAS	16.0
#define SHADOW_CONST_BIAS	0.05

#ifdef OPT_CAUSTICS
	uniform vec4 uRoomSize; // xy - minXZ, zw - maxXZ
#endif

#ifdef OPT_SHADOW
	#define SHADOW_TEXEL	vec3(1.0 / SHADOW_SIZE, 1.0 / SHADOW_SIZE, 0.0)
	uniform mat4 uLightProj;

	#ifdef OPT_VLIGHTPROJ
		varying vec4 vLightProj;
	#endif
#endif

uniform mat4 uViewProj;
uniform vec4 uViewPos;

uniform vec4 uParam;	// x - time, y - water height, z - clip plane sign, w - clip plane height
uniform vec4 uLightPos[MAX_LIGHTS];
uniform vec4 uLightColor[MAX_LIGHTS]; // xyz - color, w - radius * intensity
uniform vec4 uMaterial;	// x - diffuse, y - ambient, z - specular (rooms: 0 - flat, 1 + stains - bumps), w - alpha
uniform vec4 uFogParams;

varying vec4 vViewVec;	// xyz - dir * dist, w - coord.y * clipPlaneSign
varying vec4 vDiffuse;

#ifndef TYPE_FLASH
	varying vec3 vCoord;
	varying vec4 vNormal;	// xyz - normal dir, w - fog factor

	#ifdef OPT_SHADOW
		varying vec3 vAmbient;
		varying vec3 vLightMap;
	#endif

	varying vec4 vLight;	// lights intensity (MAX_LIGHTS == 4)
#endif

varying vec4 vTexCoord; // xy - atlas coords, zw - trapezoidal correction

#ifdef OPT_VLIGHTVEC
	varying vec3 vLightVec;
#endif

#ifdef OPT_SHADOW
	vec4 calcLightProj(vec3 coord, vec3 lightVec, vec3 normal) {
		float factor = clamp(1.0 - dot(normalize(lightVec), normal), 0.0, 1.0);
		factor *= SHADOW_NORMAL_BIAS;
		return uLightProj * vec4(coord + normal * factor, 1.0);
	}
#endif

#ifdef VERTEX

	#if defined(TYPE_ENTITY) || defined(TYPE_MIRROR)
		uniform vec4 uBasis[32 * 2];
	#else
		uniform vec4 uBasis[2];
	#endif

	#ifdef OPT_AMBIENT
		uniform vec4 uAmbient[6];
	
		vec3 calcAmbient(vec3 n) {
			vec3 sqr = n * n;
			vec3 pos = step(0.0, n);
			return	sqr.x * mix(uAmbient[1].xyz, uAmbient[0].xyz, pos.x) +
					sqr.y * mix(uAmbient[3].xyz, uAmbient[2].xyz, pos.y) +
					sqr.z * mix(uAmbient[5].xyz, uAmbient[4].xyz, pos.z);
		}
	#endif

	attribute vec4 aCoord;
	attribute vec4 aTexCoord;
	attribute vec4 aNormal;

	attribute vec4 aColor;
	attribute vec4 aLight;

	vec3 mulQuat(vec4 q, vec3 v) {
		return v + 2.0 * cross(q.xyz, cross(q.xyz, v) + v * q.w);
	}

	vec3 mulBasis(vec4 rot, vec3 pos, vec3 v) {
		return mulQuat(rot, v) + pos;
	}

	vec4 _transform() {
		#if (defined(TYPE_ENTITY) || defined(TYPE_MIRROR)) && defined(MESH_SKINNING)
			int index = int(aCoord.w);
			vec4 rBasisRot = uBasis[index];
			vec4 rBasisPos = uBasis[index + 1];
		#else
			vec4 rBasisRot = uBasis[0];
			vec4 rBasisPos = uBasis[1];
		#endif

		vec3 coord =
		#ifdef TYPE_SPRITE
			mulBasis(rBasisRot, rBasisPos.xyz + aCoord.xyz, vec3(aTexCoord.z, aTexCoord.w, 0.0) * 32767.0);
		#else
			mulBasis(rBasisRot, rBasisPos.xyz, aCoord.xyz);
		#endif

		#ifdef TYPE_ROOM
			if (aCoord.w > 0.5) {
				if (mod(aCoord.w, 2.0) > 0.5) {
					coord.y += sin(uParam.x * 3.0 + (coord.x + coord.z) * 0.006) * 20.0;
				}
			}
		#endif

		vViewVec = vec4((uViewPos.xyz - coord) * uFogParams.w, 0.0);

		#ifndef TYPE_FLASH
			#ifdef TYPE_SPRITE
				vNormal.xyz = normalize(vViewVec.xyz);
			#else
				vNormal.xyz = normalize(mulQuat(rBasisRot, aNormal.xyz));
			#endif

			float fog;
			#if defined(UNDERWATER) && !defined(OPT_UNDERWATER_FOG)
				float d = length(uViewPos.xyz - coord);
				if (uViewPos.y < uParam.y) {
					d *= (coord.y - uParam.y) / (coord.y - uViewPos.y);
				}
				fog = d * WATER_FOG_DIST;
				fog *= step(uParam.y, coord.y);
			#else
				// clear near the camera, then the haze thickens smoothly with the distance (in the units of its range)
				fog = max(0.0, length(vViewVec.xyz) - FOG_START_DIST * uFogParams.w);
				fog *= fog;
			#endif
			vNormal.w = clamp(exp(-fog), 0.0, 1.0);

			vCoord = coord;
		#endif
		return vec4(coord, rBasisPos.w);
	}

	void _diffuse() {
		vDiffuse = vec4(aColor.xyz * uMaterial.x, 1.0);
		vDiffuse.xyz *= 2.0;

		#ifdef TYPE_MIRROR
			vDiffuse.xyz = uMaterial.xyz;
		#endif

		#ifdef TYPE_FLASH
			vDiffuse.xyz += uMaterial.w;
		#endif

		#ifdef TYPE_ENTITY
			vDiffuse *= uMaterial.w;
		#endif

		#ifdef TYPE_SPRITE
			vDiffuse *= aLight.w;
		#endif

		#ifdef TYPE_ROOM
			vDiffuse *= uMaterial.w; // the next frame of the animated textures over the one shown
		#endif
	}

	void _lighting(vec3 coord) {
		#ifndef TYPE_FLASH
			vec3 lv0 = (uLightPos[0].xyz - coord) * uLightColor[0].w;
			vec3 lv1 = (uLightPos[1].xyz - coord) * uLightColor[1].w;
			vec3 lv2 = (uLightPos[2].xyz - coord) * uLightColor[2].w;
			vec3 lv3 = (uLightPos[3].xyz - coord) * uLightColor[3].w;

			#ifdef OPT_VLIGHTVEC
				vLightVec = lv0;
			#endif

			vec4 lum, att;
			#ifdef TYPE_ENTITY
				lum.x = dot(vNormal.xyz, normalize(lv0));
				att.x = dot(lv0, lv0);
			#else
				lum.x = 1.0;
				att.x = 0.0;

				#ifdef TYPE_SPRITE
					lum.x *= uMaterial.y;
				#endif

			#endif

			lum.y = dot(vNormal.xyz, normalize(lv1)); att.y = dot(lv1, lv1);
			lum.z = dot(vNormal.xyz, normalize(lv2)); att.z = dot(lv2, lv2);
			lum.w = dot(vNormal.xyz, normalize(lv3)); att.w = dot(lv3, lv3);
			vec4 light = max(vec4(0.0), lum) * max(vec4(0.0), vec4(1.0) - att);

			#if (defined(TYPE_ENTITY) || defined(TYPE_ROOM)) && defined(UNDERWATER) && defined(VERT_CAUSTICS)
				light.x *= 0.5 + abs(sin(dot(coord.xyz, vec3(1.0 / 1024.0)) + uParam.x)) * 0.75;
			#endif

			vec3 ambient;
			#ifdef TYPE_ENTITY
				#ifdef OPT_AMBIENT
					ambient = calcAmbient(vNormal.xyz);
				#else
					ambient = vec3(uMaterial.y);
				#endif
			#else
				ambient = min(uMaterial.yyy, aLight.xyz);
			#endif

			#ifdef OPT_SHADOW
				vAmbient   = ambient;
				vLight.xyz = uLightColor[1].xyz * light.y + uLightColor[2].xyz * light.z + uLightColor[3].xyz * light.w;
				vLight.w   = light.x;
				vLightMap  = aLight.xyz * light.x;

				#ifdef OPT_VLIGHTPROJ
					vLightProj = calcLightProj(coord, lv0, vNormal.xyz);
				#endif

			#else
				vLight.xyz = uLightColor[1].xyz * light.y + uLightColor[2].xyz * light.z + uLightColor[3].xyz * light.w;
				vLight.w = 0.0;

				#ifdef TYPE_ENTITY
					vLight.xyz += ambient + uLightColor[0].xyz * light.x;
				#else
					vLight.xyz += aLight.xyz * light.x;
				#endif

			#endif

			#ifdef TYPE_ROOM
				if (aCoord.w > 1.5) {
					float shimmer = sin(uParam.x * 4.0 + (coord.x * 0.008 - coord.z * 0.008)) * 0.08;
					#ifdef OPT_SHADOW
						vLightMap = clamp(vLightMap + vec3(shimmer), 0.0, 1.0);
					#else
						vLight.xyz = clamp(vLight.xyz + vec3(shimmer), 0.0, 1.0);
					#endif
				}
			#endif
		#endif
	}

	void _uv(vec3 coord) {
		vTexCoord = aTexCoord;
		#ifndef TYPE_SPRITE
			#ifdef OPT_TRAPEZOID
				vTexCoord.xy *= vTexCoord.zw;
			#endif
		#endif
	}

	void main() {
		vec4 coord = _transform();

		_diffuse();
		_lighting(coord.xyz);

		_uv(coord.xyz);

		gl_Position = uViewProj * coord;
	}

#else

	#ifdef TYPE_MIRROR
		uniform samplerCube sDiffuse;
	#else
		uniform sampler2D sDiffuse;
	#endif

	float unpack(vec4 value) {
		return dot(value, vec4(1.0, 1.0/255.0, 1.0/65025.0, 1.0/16581375.0));
	}

	#ifdef OPT_SHADOW
		#ifdef SHADOW_SAMPLER
			uniform sampler2DShadow sShadow;
			#define SHADOW(p) (FETCH_SHADOW2D(sShadow, p))
		#else
			uniform sampler2D sShadow;

			float SHADOW(vec2 p) {
				#ifdef SHADOW_DEPTH
					return texture2D(sShadow, p).x;
				#else
					return unpack(texture2D(sShadow, p));
				#endif
			}
		#endif

		float getShadow(vec3 lightVec, vec3 normal, vec4 lightProj) {
			vec3 p = lightProj.xyz / lightProj.w;
			p.z -= SHADOW_CONST_BIAS * SHADOW_TEXEL.x;

			float vis = lightProj.w;
			#ifdef TYPE_ROOM
				vis = min(vis, dot(normal, lightVec));
			#endif
			if (min(vis, min(p.x, p.y)) < 0.0 || max(p.x, p.y) > 1.0) return 1.0;

			#ifdef SHADOW_SAMPLER
				float rShadow = SHADOW(p);
			#else
				#ifndef OPT_SHADOW_ONETAP
					vec4 samples = vec4(SHADOW(                  p.xy),
										SHADOW(SHADOW_TEXEL.xz + p.xy),
										SHADOW(SHADOW_TEXEL.zy + p.xy),
										SHADOW(SHADOW_TEXEL.xy + p.xy));

					samples = step(vec4(p.z), samples);

					vec2 f = fract(p.xy / SHADOW_TEXEL.xy);
					samples.xy = mix(samples.xz, samples.yw, f.x);
					float rShadow = mix(samples.x, samples.y, f.y);
				#else
					float rShadow = step(p.z, SHADOW(p.xy));
				#endif
			#endif

			float fade = clamp(dot(lightVec, lightVec), 0.0, 1.0);
			return rShadow + (1.0 - rShadow) * fade;
		}

		float getShadow(vec3 lightVec, vec3 normal) {
			#ifndef OPT_VLIGHTPROJ
				vec4 vLightProj = calcLightProj(vCoord, lightVec, normal);
			#endif
			return getShadow(lightVec, normal, vLightProj);
		}
	#endif

	#ifdef OPT_CAUSTICS
		uniform sampler2D sReflect;

		float calcCaustics(vec3 n) {
			if (n.y >= 0.0) return 0.0;
			vec2 cc = clamp((vCoord.xz - uRoomSize.xy) / uRoomSize.zw, vec2(0.0), vec2(1.0));
			vec2 border = vec2(256.0) / uRoomSize.zw;
			vec2 fade   = smoothstep(vec2(0.0), border, cc) * (1.0 - smoothstep(vec2(1.0) - border, vec2(1.0), cc));
			return texture2D(sReflect, cc).x * (-n.y) * fade.x * fade.y;
		}
	#endif

	#ifdef OPT_CONTACT
		uniform vec4 uContacts[MAX_CONTACTS];
	
		float getContactAO(vec3 p, vec3 n) {
			if (uContacts[0].w < 0.0) return 1.0; // disabled (e.g. reflection pass)
			if (uContacts[0].w > 0.0) {
				vec3 d0 = uContacts[0].xyz - p;
				if (dot(d0, d0) > 4194304.0) return 1.0; // > 2048 units from Lara: AO < 0.4%
			}
			float res = 1.0;
			for (int i = 0; i < MAX_CONTACTS; i++) {
				vec3  v = uContacts[i].xyz - p;
				float a = uContacts[i].w;
				float o = a * clamp(dot(n, v), 0.0, 1.0) / dot(v, v);
				res *= clamp(1.0 - o, 0.0, 1.0);
			}
			return res;
		}
	#endif

	#if defined(OPT_NORMALMAP) && defined(TYPE_ROOM)
		#define BUMP
		uniform sampler2D sNormal;

		// the normal of the normal map of the texture, its tangents from the derivatives of the place and the texture
		// coords on the screen (no tangents in the vertices)
		vec3 bumpNormal(vec3 N, vec3 p, vec2 uv) {
			vec3 dp1  = dFdx(p);
			vec3 dp2  = dFdy(p);
			vec2 duv1 = dFdx(uv);
			vec2 duv2 = dFdy(uv);
			vec3 dp2perp = cross(dp2, N);
			vec3 dp1perp = cross(N, dp1);
			vec3 T = dp2perp * duv1.x + dp1perp * duv2.x;
			vec3 B = dp2perp * duv1.y + dp1perp * duv2.y;
			float d = max(dot(T, T), dot(B, B));
			if (d <= 0.0) return N;
			float inv = inversesqrt(d);
			vec2 m = texture2D(sNormal, uv).xy * 2.0 - 1.0;
			float z = sqrt(max(0.01, 1.0 - dot(m, m)));
			m *= BUMP_STRENGTH;
			return normalize(T * (inv * m.x) + B * (inv * m.y) + N * z);
		}

		// the light of the room is in its vertices, it takes the bumps as they turn to the main light of the room or away
		// from it, the light kept in front of the surface
		float bumpLight(vec3 N, vec3 bump, vec3 lightVec) {
			vec3 L = dot(lightVec, lightVec) > 1e-8 ? normalize(lightVec) : N;
			L = normalize(L + N * 1.001);
			// a bump turned away from the surface takes less light anyway, the light of a surface stays as it was on
			// the whole, only its light and dark change
			return clamp(dot(bump, L) / max(dot(N, L) * dot(bump, N), 0.2), 0.5, 1.5);
		}

// a string of its own from here, MSVC takes no longer ones )====" R"====(
		// the stains of the surfaces, a texture is too clean on its own
		float grimeHash(vec3 p) {
			p = fract(p * vec3(0.1031, 0.1030, 0.0973));
			p += dot(p, p.yxz + 33.33);
			return fract((p.x + p.y) * p.z);
		}

		float grimeNoise(vec3 p) {
			vec3 i = floor(p);
			vec3 f = p - i;
			f = f * f * (3.0 - 2.0 * f);
			vec2 e = vec2(0.0, 1.0);
			return mix(mix(mix(grimeHash(i),         grimeHash(i + e.yxx), f.x),
			               mix(grimeHash(i + e.xyx), grimeHash(i + e.yyx), f.x), f.y),
			           mix(mix(grimeHash(i + e.xxy), grimeHash(i + e.yxy), f.x),
			               mix(grimeHash(i + e.xyy), grimeHash(i + e.yyy), f.x), f.y), f.z);
		}

		// how much darker the stains make a place, they are laid out in the world to go on from one texture to the next:
		// large ones, streaks down the walls, and grains that fade out before they get finer than the pixels
		float grime(vec3 p, vec3 N) {
			float px = max(length(dFdx(p)), length(dFdy(p))); // the size of a pixel
			vec3  q  = p + 60.0 * (grimeNoise(p / 170.0) - 0.5);
			vec3  r  = p + 9.0 * (grimeNoise(p / 31.0 + 3.0) - 0.5);

			float large  = grimeNoise(q / 620.0) * 0.6 + grimeNoise(q / 210.0 + 17.0) * 0.4;
			float streak = grimeNoise(q * vec3(1.0 / 70.0, 1.0 / 900.0, 1.0 / 70.0) + 41.0);
			float medium = (grimeNoise(p / 48.0 + 7.0) - 0.5) * (1.0 - clamp(px / 24.0, 0.0, 1.0));
			vec3  fine   = vec3(grimeNoise(r / 36.0), grimeNoise(r / 15.0 + 5.0), grimeNoise(r / 6.5 + 11.0)) - 0.5;
			vec3  fade   = 1.0 - smoothstep(vec3(0.3), vec3(0.75), px / vec3(36.0, 15.0, 6.5));

			float stain = smoothstep(0.42, 0.75, large + medium * 0.35);
			stain += (1.0 - smoothstep(0.3, 0.7, abs(N.y))) * smoothstep(0.55, 0.9, streak) * 0.45;
			return stain * 0.32 + medium * 0.2 + dot(fine, fade * vec3(0.44, 0.625, 0.625));
		}

		// stained in the color of the dark parts of its texture (Atlas::darkColor), not in black. A bright texture takes
		// less of them, they stand out on it, and the snow and the ice, bright and blue, stay clean
		vec3 stainColor(vec3 color, vec3 N, vec3 p, vec2 uv, float strength) {
			const vec3 LUM = vec3(0.299, 0.587, 0.114);
			float lum  = dot(color, LUM);
			float snow = smoothstep(0.3, 0.55, lum) * smoothstep(0.0, 0.07, color.z - color.x);
			float d    = clamp(grime(p, N) * strength, -0.3, 0.7) * (1.0 - 0.88 * snow) * (1.0 - 0.8 * smoothstep(0.1, 0.6, lum));
			vec3  dark = vec3(texture2D(sNormal, uv).zw, 0.0);
			dark.z = max(0.0, 1.0 - dark.x - dark.y);
			dark *= lum / dot(dark, LUM);
			return mix(color, dark, clamp(d * 1.8, 0.0, 0.85)) * (1.0 - d);
		}
	#endif

	float calcSpecular(vec3 normal, vec3 viewVec, vec3 lightVec, vec4 color, float intensity) {
		if (intensity <= 0.0) return 0.0;
		vec3 vv = normalize(viewVec);
		vec3 rv = reflect(-vv, normal);
		vec3 lv = normalize(lightVec);
		float s = max(0.0, dot(rv, lv));
		s *= s; s *= s; s *= s;
		return s * intensity;
	}

	void main() {
		vec2 uv = vTexCoord.xy;
		vec4 color;
		#ifdef TYPE_MIRROR
			vec3 rv = reflect(-normalize(vViewVec.xyz), normalize(vNormal.xyz));
			color = textureCube(sDiffuse, normalize(rv));
		#else
			#ifndef TYPE_SPRITE
				#ifdef OPT_TRAPEZOID
					uv /= vTexCoord.zw;
				#endif
			#endif
			color = texture2D(sDiffuse, uv);
		#endif

		#ifdef ALPHA_TEST
//color = vec4(1, 0, 0, 1);
			if (color.w <= 0.5)
				discard;
		#endif

		#ifdef BUMP
			if (uMaterial.z > 1.0)
				color.xyz = stainColor(color.xyz, normalize(vNormal.xyz), vCoord, uv, uMaterial.z - 1.0);
		#endif

		color *= vDiffuse;

		#if !defined(TYPE_FLASH) && !defined(TYPE_MIRROR)

			#ifndef OPT_VLIGHTVEC
				vec3 vLightVec = (uLightPos[0].xyz - vCoord) * uLightColor[0].w;
			#endif

			vec3 normal = normalize(vNormal.xyz);

			#ifdef BUMP
				float rBump = (uMaterial.z > 0.0) ? bumpLight(normal, bumpNormal(normal, vCoord, uv), vLightVec) : 1.0;
			#endif

			#ifdef TYPE_ENTITY
				float rSpecular = uMaterial.z;
			#endif

			#ifdef OPT_SHADOW
				vec3 light = vLight.xyz;

				#if defined(TYPE_ENTITY) || defined(TYPE_ROOM)
					float rShadow = getShadow(vLightVec, normal);
				#endif

				#ifdef TYPE_ENTITY
					rSpecular *= rShadow;
					light += vAmbient + uLightColor[0].xyz * (vLight.w * rShadow);
				#endif

				#ifdef TYPE_ROOM
					light += mix(vAmbient, vLightMap, rShadow);
				#endif

				#ifdef TYPE_SPRITE
					light += vLightMap;
				#endif

			#else
				vec3 light = vLight.xyz;
			#endif

			#ifdef UNDERWATER
				float uwSign = 1.0;
				#ifdef TYPE_ENTITY
					uwSign = step(uParam.y, vCoord.y);
				#endif

				#ifdef OPT_CAUSTICS
				// murky water: the light of the caustics fades with the depth, and only as much of it gets there as the place is lit
					#ifdef OPT_SHADOW
						#ifdef TYPE_ROOM
							vec3 rLit = vLightMap;
						#else
							vec3 rLit = vAmbient;
						#endif
					#else
						vec3 rLit = light;
					#endif
					float rCaustics = min(1.0, dot(rLit, vec3(0.299, 0.587, 0.114)) * 2.0);
					rCaustics *= exp(-max(0.0, vCoord.y - uParam.y) * WATER_CAUSTICS_DIST);
					light += calcCaustics(normal) * rCaustics * uwSign;
				#endif
			#endif

			#ifdef OPT_CONTACT
				light *= getContactAO(vCoord, normal) * 0.5 + 0.5;
			#endif

			#ifdef BUMP
				light *= rBump;
			#endif

			color.xyz *= light;

			#if defined(TYPE_ENTITY) && defined(OPT_UNDERWATER_FOG)
				float specular = calcSpecular(normal, vViewVec.xyz, vLightVec, uLightColor[0], rSpecular);
				#ifdef UNDERWATER
					specular *= (1.0 - uwSign);
				#endif
				color.xyz += specular;
			#endif

			#ifdef UNDERWATER
				vec3 haze = UNDERWATER_COLOR * 0.2 * color.w;
				#ifdef TYPE_SPRITE
					haze *= step(0.000001, uFogParams.w); // no fog set, an additive sprite: it would add the haze over all of it
				#endif
				#ifdef OPT_UNDERWATER_FOG
					float dist;
					if (uViewPos.y < uParam.y)
						dist = abs((vCoord.y - uParam.y) / normalize(uViewPos.xyz - vCoord.xyz).y);
					else
						dist = length(uViewPos.xyz - vCoord.xyz);
					float fog = clamp(exp(-dist * WATER_FOG_DIST * uwSign), 0.0, 1.0);
					dist += vCoord.y - uParam.y;
					color.xyz *= mix(vec3(1.0), UNDERWATER_COLOR, clamp(dist * WATER_COLOR_DIST * uwSign, 0.0, 2.0));
					color.xyz = mix(haze, color.xyz, fog);
				#else
					color.xyz = mix(color.xyz, color.xyz * UNDERWATER_COLOR, uwSign);
					color.xyz = mix(haze, color.xyz, vNormal.w);
				#endif
			#else
				color.xyz = mix(uFogParams.xyz * color.w, color.xyz, vNormal.w); // premultiplied as the color
			#endif
		#endif

		fragColor = color;
	}

#endif
)===="
