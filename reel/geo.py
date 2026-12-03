"""Conversion lon/lat -> x/y du réseau SUMO sans pyproj (interpolation linéaire, précise à quelques cm sur 500 m)."""
import re

def transfo(net_file):
    tete = open(net_file, encoding="utf-8").read(4000)
    o = [float(v) for v in re.search(r'origBoundary="([^"]+)"', tete).group(1).split(",")]
    c = [float(v) for v in re.search(r'convBoundary="([^"]+)"', tete).group(1).split(",")]
    def f(lon, lat):
        return (c[0] + (lon - o[0]) / (o[2] - o[0]) * (c[2] - c[0]),
                c[1] + (lat - o[1]) / (o[3] - o[1]) * (c[3] - c[1]))
    def inv(x, y):
        return (o[0] + (x - c[0]) / (c[2] - c[0]) * (o[2] - o[0]),
                o[1] + (y - c[1]) / (c[3] - c[1]) * (o[3] - o[1]))
    return f, inv
