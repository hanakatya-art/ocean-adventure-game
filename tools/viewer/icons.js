const shapes = {
  fish: '<path d="M2 12q7-10 16-1l4-4v10l-4-4Q9 22 2 12ZM9 8l2-3 4 3M9 16l2 3 3-3M9 8q-3 4 0 8"/><circle cx="6" cy="11.4" r=".68"/>',
  ladder:
    '<path d="M9 2H6v20M21 2h-3v20M6 6h12M6 10h12M6 14h12M6 18h12M2 6v15h20v-6"/>',
  pump: '<path d="M4 22h15M6 22V9h8v13M10 9V5M3 7l17-5M14 12h6v4M20 18q-3 4 0 4t0-4Z"/>',
  sword:
    '<path d="M7.8 13.5C12 9.7 17.2 8 20.8 2.4c-.1 6.7-4.9 11-10.7 14.4m-4-5.5 6.6 7.2M9.2 16 4 21l-1-1 5.1-5m3.7 3c-1.7 3.2-4.8 3.8-7.8 3"/>',
  pistol:
    '<path d="M1.5 6h15l2.6 3h2.4v3H19l2.1 6.4-4.9 1-2.3-7.1h-3.5l-2.5-2.2H1.5zM5 6v4.1M12.1 12c-2 4 3.4 3.6 3.1 1.6m2-6 1.7-3"/>',
  scope:
    '<path d="m19.3 3.2 3 7.1-9.6 3.2L10.4 8l8.9-4.8zm-8.4 5.9-6.1 3.2 1.6 4.1 5.8-2.9M4.8 13l-3.1 1.7 1.1 3.2 3.7-1.5M13 14l-5 7m5-7 4 7"/>',
  map: '<path d="m2 6 6-3 8 3 6-3v15l-6 3-8-3-6 3zm6-3v15m8-12v15"/>',
  back: '<path d="m6 6 12 12M6 18 18 6"/>',
  marker:
    '<path d="M19 10c0 4.3-7 12-7 12S5 14.3 5 10a7 7 0 1 1 14 0Z"/><circle cx="12" cy="10" r="2.2"/>',
  crosshair:
    '<circle cx="12" cy="12" r="7"/><path d="M12 2v5m0 10v5M2 12h5m10 0h5"/>',
};
export function icon(id) {
  if (!shapes[id])
    return '<svg aria-hidden="true"><use href="#' + id + '"/></svg>';
  return '<svg aria-hidden="true" viewBox="0 0 24 24">' + shapes[id] + "</svg>";
}
