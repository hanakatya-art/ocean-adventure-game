const shapes = {
  ship: '<path d="M3 16.5h18l-3.5 4h-10zM11.7 16V2l5 1.7-5 .8M10 5 4 14h6zm4 1c3 1.8 5 5.2 5.8 8H14z"/>',
  wheel:
    '<circle cx="12" cy="12" r="7.6"/><circle cx="12" cy="12" r="2.3"/><path d="M12 1.5v8m0 5v8M1.5 12h8m5 0h8M4.6 4.6l5.7 5.7m3.4 3.4 5.7 5.7m0-14.8-5.7 5.7m-3.4 3.4-5.7 5.7"/>',
  sail: '<path d="M11 20V2m0 1c1 0 5-1 8 1.4l-8 1M8.5 8.2l-6 8.7h6zM14 8c3.7 2.7 5.4 5.5 6.5 9H14zM3 20c3 2.9 5-1.5 9 0 3.5 1.7 5.9-1.5 9 0"/>',
  anchor:
    '<circle cx="12" cy="5" r="2.45"/><path d="M12 7.5V22M7.6 10.5h8.8M3 14c.8 4 5 6.5 9 8 4-1.5 8.2-4 9-8M2.4 17l.6-3 3.1.8m11.9 0 3-.8.6 3"/>',
  port: '<path d="m3 6 2-2 15.6 6.2a2.2 2.2 0 0 1-1.6 4L4 9zm4.6-.9L6.1 9.7m6.4-2.3-1.4 4M5.6 18.5H2l3.3-6.9 2 .8m4 6.1h3M14 14l-1-2"/><circle cx="8.6" cy="18.3" r="2.7"/><circle cx="18" cy="18.3" r="2.7"/>',
  hammer:
    '<path d="m15 4 4.8 4.8-2.9 2.9-1.8-1.6L5 21l-2-2.3L13 8.1l-1.9-1.9C9.9 5 7.6 5 6 5.7 7.9 2.6 12.2 1.5 15 4zm4.8 4.8 1.6 1.5-3 3-1.5-1.6"/>',
  sword:
    '<path d="M7.8 13.5C12 9.7 17.2 8 20.8 2.4c-.1 6.7-4.9 11-10.7 14.4m-4-5.5 6.6 7.2M9.2 16 4 21l-1-1 5.1-5m3.7 3c-1.7 3.2-4.8 3.8-7.8 3"/>',
  pistol:
    '<path d="M1.5 6h15l2.6 3h2.4v3H19l2.1 6.4-4.9 1-2.3-7.1h-3.5l-2.5-2.2H1.5zM5 6v4.1M12.1 12c-2 4 3.4 3.6 3.1 1.6m2-6 1.7-3"/>',
  scope:
    '<path d="m19.3 3.2 3 7.1-9.6 3.2L10.4 8l8.9-4.8zm-8.4 5.9-6.1 3.2 1.6 4.1 5.8-2.9M4.8 13l-3.1 1.7 1.1 3.2 3.7-1.5M13 14l-5 7m5-7 4 7"/>',
  map: '<path d="m2 6 6-3 8 3 6-3v15l-6 3-8-3-6 3zm6-3v15m8-12v15"/>',
  sun: '<circle cx="12" cy="12" r="4.2"/><path d="M12 1.5v3m0 15v3M1.5 12h3m15 0h3M4.6 4.6l2.1 2.1m10.6 10.6 2.1 2.1m0-14.8-2.1 2.1M6.7 17.3l-2.1 2.1"/>',
  moon: '<path d="M20.9 14.2A9.3 9.3 0 0 1 9.8 3.1a9.1 9.1 0 1 0 11.1 11.1z"/>',
  storm:
    '<path d="M6 15A4 4 0 0 1 6 7a6 6 0 0 1 12 1 3.65 3.65 0 0 1-.4 7.2M13 10l-4.5 6.5H13L10 22l6-8h-4z"/>',
  snow: '<path d="M12 2v20M3.3 7l17.4 10M3.3 17 20.7 7M9 3l3 3 3-3M9 21l3-3 3 3M3 11l3.8-1.8L6 5m12 14-.8-4.2L21 13M6 19l.8-4.2L3 13m18-2-3.8-1.8L18 5"/>',
  cyclone:
    '<path d="M20 3C12 1 4 4 4 11a7 7 0 0 0 12.3 4.7M4 21c8 2 16-1 16-8A7 7 0 0 0 7.7 8.3"/><circle cx="12" cy="12" r="2.5"/>',
  camera:
    '<rect x="2" y="6" width="20" height="14" rx="3"/><path d="m7 6 2-3h6l2 3"/><circle cx="12" cy="13" r="4"/>',
  pause: '<path stroke-width="3.4" d="M8 5v14M16 5v14"/>',
  wind: '<path d="M2 8h11a3 3 0 1 0-3-3m-8 7h17a2.6 2.6 0 1 0-2.5-3M2 16h11a3 3 0 1 1-3 3"/>',
  compass: '<circle cx="12" cy="12" r="9.5"/><path d="m17 7-3 7-7 3 3-7z"/>',
  back: '<path d="m6 6 12 12M6 18 18 6"/>',
  eye: '<path d="M1.5 12S5 5 12 5s10.5 7 10.5 7S19 19 12 19 1.5 12 1.5 12Z"/><circle cx="12" cy="12" r="3"/>',
  marker:
    '<path d="M19 10c0 4.3-7 12-7 12S5 14.3 5 10a7 7 0 1 1 14 0Z"/><circle cx="12" cy="10" r="2.2"/>',
  crosshair:
    '<circle cx="12" cy="12" r="7"/><path d="M12 2v5m0 10v5M2 12h5m10 0h5"/>',
  sound:
    '<path d="M3 9h4l5-4v14l-5-4H3zm13-1a6 6 0 0 1 0 8m3-11a10 10 0 0 1 0 14"/>',
  mute: '<path d="M3 9h4l5-4v14l-5-4H3zm13 0 6 6m0-6-6 6"/>',
};
shapes.starboard =
  '<g transform="translate(24 0) scale(-1 1)">' + shapes.port + "</g>";
export function icon(id) {
  return (
    '<svg aria-hidden="true" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-linecap="round" stroke-linejoin="round" stroke-width="1.65">' +
    shapes[id] +
    "</svg>"
  );
}
