export const REPO = 'https://github.com/thomashbrnrd/mako';
export const DOWNLOAD = `${REPO}/releases/latest/download`;
export const link = path => `${import.meta.env.BASE_URL.replace(/\/$/, '')}/${path}`;
export const day = date => new Date(date).toLocaleDateString('en-GB', { day: 'numeric', month: 'long', year: 'numeric', timeZone: 'UTC' });
