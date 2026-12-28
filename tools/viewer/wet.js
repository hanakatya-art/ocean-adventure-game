import * as T from "three";
import sky from "./sky.glsl";
import coating from "./coating.glsl";
import film from "./film.glsl";

export function wetMaterial(material, shared) {
  const surface = SEA_DATA.surfaces[material.name];
  if (!surface) throw new Error("알 수 없는 재질 " + material.name);
  const { rain, tidal, coat } = surface;
  const profile = new T.Vector3(rain, tidal, coat);
  const isDeck = material.name === "Deck";
  material.onBeforeCompile = (shader) => {
    Object.assign(shader.uniforms, {
      oaSun: shared.sun,
      oaEnv: shared.env,
      oaWx: shared.wx,
      oaProfile: {
        value: profile,
      },
    });
    if (isDeck)
      for (const key of [
        "planeOrigin",
        "planeUp",
        "camRight",
        "camUp",
        "camForward",
        "boards",
        "seconds",
      ])
        shader.uniforms[key] = shared[key];
    shader.vertexShader = shader.vertexShader
      .replace(
        "#include <common>",
        `#include <common>
varying vec3 oaPosition;`,
      )
      .replace(
        "#include <worldpos_vertex>",
        `#include <worldpos_vertex>
oaPosition = (modelMatrix * vec4(transformed,1.)).xyz;`,
      );
    const declarations = isDeck
      ? `
      uniform vec4 planeOrigin;
      uniform vec3 planeUp, camRight, camUp, camForward;
      uniform sampler2D boards;
      uniform float seconds;
      ${film}`
      : "";
    const reflection = isDeck
      ? `
      outgoingLight += texelRoughness.r*OA_film(oaWorld(oaPosition),oaView,oaNormal,oaCoat,
        texelRoughness.g,oaSun,oaWx,oaEnv,seconds,planeOrigin,oaWorld(planeUp),camRight,camUp,camForward,boards,1.);`
      : "";
    shader.fragmentShader = shader.fragmentShader
      .replace(
        "#include <common>",
        `#include <common>
      varying vec3 oaPosition;
      uniform vec3 oaSun, oaProfile;
      uniform vec4 oaEnv, oaWx;
      vec3 oaWorld(vec3 p){return vec3(p.x,-p.z,p.y);}
      ${sky}
      ${coating}
      ${declarations}`,
      )
      .replace(
        "#include <roughnessmap_fragment>",
        `#include <roughnessmap_fragment>
      vec3 oaCoat = OA_coating(oaPosition.y,texelRoughness.g,roughness,oaProfile,oaWx);
      diffuseColor.rgb *= oaCoat.y;
      roughnessFactor = oaCoat.x;`,
      )
      .replace(
        "#include <opaque_fragment>",
        `vec3 oaNormal = oaWorld(inverseTransformDirection(normal,viewMatrix));
      vec3 oaView = oaWorld(inverseTransformDirection(normalize(vViewPosition),viewMatrix));
      outgoingLight += texelRoughness.r*OA_glaze(oaNormal,oaView,diffuseColor.rgb,metalnessFactor,oaCoat,oaSun,oaWx,oaEnv);
      ${reflection}
      #include <opaque_fragment>`,
      );
  };
  material.customProgramCacheKey = () =>
    isDeck ? "deck-film" : "first-sea-finish";
}
