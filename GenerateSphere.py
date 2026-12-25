# x = rsin(p)sin(t)
# y = rcos(p)
# z = rsin(p)cos(t)
# (p = phi and t = theta)

import math
from math import sin, cos

r = 0.5
# n: number of horizontal bands
# p: pi * i / n
n = 18
# m: number of vertical bands
# t: 2 * pi * j / m
m = 36

vertex_data = []
for i in range(n + 1):
    p = math.pi * i / n
    for j in range(m + 1):
        t = 2 * math.pi * j / m
        nx = sin(p) * sin(t)
        ny = cos(p)
        nz = sin(p) * cos(t)
        v = (
            r * sin(p) * sin(t),
            r * cos(p),
            r * sin(p) * cos(t),
            math.fabs(cos(j)),
            1.0,
            1.0,
            j / m,
            1 - i / n,
            nx,
            ny,
            nz,
        )
        vertex_data.append(v)

index_data = []
for i in range(n):
    for j in range(m):
        a = i * (m + 1) + j
        b = a + m + 1
        if i != 0:
            index_data.append((a, b, a + 1))
        if i != n - 1:
            index_data.append((a + 1, b, b + 1))

with open("./Sphere.hpp", "w") as f:
    f.write("#pragma once\n")
    f.write('#include "external/glad/include/glad/glad.h"\n\n')
    f.write("constexpr GLfloat sphereVertexData[] = {")
    for v in vertex_data:
        for val in v:
            f.write(f"{val}, ")
    f.write("};\n\n")
    f.write("constexpr GLuint sphereIndexData[] = {")
    for v in index_data:
        for val in v:
            f.write(f"{val}, ")
    f.write("};\n")
