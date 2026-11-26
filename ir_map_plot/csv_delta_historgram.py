#!/usr/bin/env python3

import sys
import matplotlib as mpl
mpl.use('Agg')
import matplotlib.pyplot as plt
import numpy as np

from numpy import ma,sqrt

#regexp = r"\+\s+nv1_(\d+)_(\d+)\s+=\s+(.*)"
#nominal_voltage = float(1.05)
#stepping = 100

#output = np.fromregex(sys.argv[1], regexp,
#                    [('x', np.int64), ('y', np.int64), ('value', np.float64)])
#np.savetxt('output.txt', output, fmt='%u_%u,%.9e')
output = np.genfromtxt(sys.argv[1], delimiter=',', dtype=[('x', np.int64), ('y', np.int64), ('value1', np.float64), ('value2', np.float64)])

X, X_idx = np.unique(output['x'], return_inverse=True)
Y, Y_idx = np.unique(output['y'], return_inverse=True)

val1_array = np.empty(Y.shape + X.shape)
# nan will happen in stack via point in different net intersection
val1_array.fill(np.nan)
val1_array[Y_idx, X_idx] = output['value1']

val2_array = np.empty(Y.shape + X.shape)
# nan will happen in stack via point in different net intersection
val2_array.fill(np.nan)
val2_array[Y_idx, X_idx] = output['value2']

data = val2_array - val1_array
print("Data Difference: ")
print(np.amin(data))
print(np.amax(data))
# interpolate the 'nan' values
#for i in range(0, len(Y)):
#    for j in range(1, len(X) - 1):
#        if np.isnan(vals_array[i, j]):
#            vals_array[i, j] = (vals_array[i, j-1] +
#                    (vals_array[i, j+1] - vals_array[i, j-1]) * (X[j] - X[j-1]) / (X[j+1] - X[j-1]))
f = open('data_diff.txt', 'w')
for i in range(0, len(Y)):
    for j in range(0, len(X)):
        f.write('%u,%u,%.9e\n' % (X[j], Y[i], data[i, j]))
f.close()

diff_ratio = data / val1_array * 100
print("Data Difference (Relative): ")
print("Min: %.8f%%" % np.amin(diff_ratio))
print("Max: %.8f%%" % np.amax(diff_ratio))
f = open('data_diff_ratio.txt', 'w')
for i in range(0, len(Y)):
    for j in range(0, len(X)):
        f.write('%u,%u,%.9e\n' % (X[j], Y[i], diff_ratio[i, j]))
f.close()
##vals_array = np.rot90(vals_array, 3)
#vals_array = np.transpose(vals_array)
#plt.figure()
#cmap=plt.cm.Reds
#Q = plt.pcolor(vals_array, cmap=cmap)
#plt.axis([0, len(X), 0, len(Y)])
#plt.colorbar()
#plt.savefig('voltage.png')

#plt.figure()
## 1st index (Y) direction gradient
#U = np.gradient(vals_array)[0]
##U = np.zeros(Y.shape + X.shape)
##U.fill(0)
## 2nd index (X) direction gradient
#V = np.gradient(vals_array)[1]
##print V
#f = open('voltage_gradient_x.txt', 'w')
#for i in range(0, len(Y)):
#    for j in range(0, len(X)):
#        f.write('%8u %8u %.9e\n' % (X[j], Y[i], V[i, j]))
#f.close()
#f = open('voltage_gradient_y.txt', 'w')
#for i in range(0, len(Y)):
#    for j in range(0, len(X)):
#        f.write('%8u %8u %.9e\n' % (X[j], Y[i], U[i, j]))
#f.close()
#C = sqrt(U**2 + V**2)
#Q = plt.quiver(X, Y, 2*U, 2*V, C, units='inches', scale=5)
#plt.axis([1645725, 1721200, 1646725, 1724544])
#plt.colorbar()
#plt.savefig('voltage_gradient.png')

#voltage_nom = 1 - (np.absolute(vals_array - nominal_voltage/2) / nominal_voltage)
#voltage_nom = vals_array / nominal_voltage
#voltage_nom = np.absolute((vals_array / nominal_voltage) - 0.5)
#voltage_nom = 0.5 - np.absolute((vals_array / nominal_voltage) - 0.5)
#voltage_nom = voltage_nom * 100
#voltage_nom = nominal_voltage/2 - np.absolute(vals_array - nominal_voltage/2)

#Q = plt.quiver(X, Y, U, V, units='width')
#bounds = [0.125, 0.25, 0.375, 0.5]
#norm = mpl.colors.BoundaryNorm(bounds, cmap.N)
#Q = plt.quiver(X, Y, U, V, C, units='inches', scale=1, cmap=cmap, norm=norm)
#qk = plt.quiverkey(Q, 0.9, 0.9, 2, r'$2 \frac{m}{s}$', labelpos='E',
#                   coordinates='figure')

fig = plt.figure(figsize=(18, 5))

cmap=plt.get_cmap('hot')
upper_bound=0.015
bounds = np.arange(0,
        upper_bound+upper_bound/10*2,
       upper_bound/10, np.float64)
norm = mpl.colors.BoundaryNorm(bounds, cmap.N)
ax = fig.add_subplot(1, 3, 1)
ax.set_title("Original Data\nMin=%.8f\nMax=%.8f" % (np.amin(val1_array), np.amax(val1_array)))
ax.set_xlabel('X Position (nm)')
ax.set_ylabel('Y Position (nm)')
im = ax.pcolormesh(X, Y, val1_array, cmap=cmap, norm=norm)
ax.axis([np.min(X), np.max(X), np.min(Y), np.max(Y)])
fig.colorbar(im, ax=ax, cmap=cmap, norm=norm, boundaries=bounds, ticks=bounds)

ax = fig.add_subplot(1, 3, 2)
ax.set_title("Modified Data\nMin=%.8f\nMax=%.8f" % (np.amin(val2_array), np.amax(val2_array)))
ax.set_xlabel('X Position (nm)')
ax.set_ylabel('Y Position (nm)')
im = ax.pcolormesh(X, Y, val2_array, cmap=cmap, norm=norm)
ax.axis([np.min(X), np.max(X), np.min(Y), np.max(Y)])
fig.colorbar(im, ax=ax, cmap=cmap, norm=norm, boundaries=bounds, ticks=bounds)

cmap=plt.get_cmap('seismic')
#upper_bound=0.015
lower_bound=-upper_bound
bin_range=(upper_bound-lower_bound)/20
bounds = np.arange(lower_bound-bin_range,
        upper_bound+bin_range*2,
       bin_range, np.float64)
norm = mpl.colors.BoundaryNorm(bounds, cmap.N)
ax = fig.add_subplot(1, 3, 3)
ax.set_title("Data Difference\nMin=%.8f\nMax=%.8f" % (np.amin(data), np.amax(data)))
ax.set_xlabel('X Position (nm)')
ax.set_ylabel('Y Position (nm)')
im = ax.pcolormesh(X, Y, data, cmap=cmap, norm=norm)
ax.axis([np.min(X), np.max(X), np.min(Y), np.max(Y)])
fig.colorbar(im, ax=ax, cmap=cmap, norm=norm, boundaries=bounds, ticks=bounds)

plt.tight_layout()
fig.savefig('data_cmp.png')

fig = plt.figure(figsize=(16,10))
cmap=plt.get_cmap('seismic')
#bounds = np.arange(np.amin(data),
#        np.amax(data) + (np.amax(data) - np.amin(data))/20,
#        (np.amax(data) - np.amin(data))/20, np.float64)
#upper_bound=abs(-0.000260448571429)/2
#upper_bound=np.amax(np.abs(data))
#bounds = np.arange(-upper_bound,
#        upper_bound+upper_bound*2/10,
#       upper_bound/10, np.float64)
#bounds = np.arange(-np.amax(np.abs(data)),
#        np.amax(np.abs(data))+np.amax(np.abs(data))*2/20,
#        np.amax(np.abs(data))*2/20, np.float64)
#bounds = [x*0.015*0.5 for x in
#        [-1.0, -0.9, -0.8, -0.7, -0.6, -0.5, -0.4, -0.3, -0.2, -0.1,
#        0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0]
#        ]
#bounds = [x*0.015 for x in
#        [-1.0, -0.9, -0.8, -0.7, -0.6, -0.5, -0.4, -0.3, -0.2, -0.1,
#        0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0]
#        ]
#norm = mpl.colors.BoundaryNorm(bounds, cmap.N)
ax = fig.add_subplot(1, 1, 1)
ax.set_title("Data Difference\nMin=%.8f\nMax=%.8f" % (np.amin(data), np.amax(data)))
ax.set_xlabel('X Position (nm)')
ax.set_ylabel('Y Position (nm)')
#im = ax.pcolormesh(X, Y, data, cmap=cmap, norm=norm)
#fig.colorbar(im, ax=ax, cmap=cmap, norm=norm, boundaries=bounds, ticks=bounds)
ax.axis([np.min(X), np.max(X), np.min(Y), np.max(Y)])
im = ax.pcolormesh(X, Y, data, cmap=cmap, norm=norm)
fig.colorbar(im, ax=ax, cmap=cmap, norm=norm, boundaries=bounds, ticks=bounds)
plt.tight_layout()
fig.savefig('data_diff.png')

fig = plt.figure(figsize=(16,10))
cmap=plt.get_cmap('seismic')
upper_bound=100.0
lower_bound=-upper_bound
bin_range=(upper_bound-lower_bound)/20
bounds = np.arange(lower_bound-bin_range,
        upper_bound+bin_range*2,
       bin_range, np.float64)
norm = mpl.colors.BoundaryNorm(bounds, cmap.N)
ax = fig.add_subplot(1, 1, 1)
ax.set_title("Data Difference (Relative)\nMin=%.8f%%\nMax=%.8f%%" % (np.amin(diff_ratio), np.amax(diff_ratio)))
ax.set_xlabel('X Position (nm)')
ax.set_ylabel('Y Position (nm)')
ax.axis([np.min(X), np.max(X), np.min(Y), np.max(Y)])
im = ax.pcolormesh(X, Y, diff_ratio, cmap=cmap, norm=norm)
fig.colorbar(im, ax=ax, cmap=cmap, norm=norm, boundaries=bounds, ticks=bounds)
plt.tight_layout()
fig.savefig('data_diff_ratio.png')

if len(sys.argv) >= 3:
  hotspot_max=0
  hotspot_min=sys.maxsize
  hotspot_sum=0
  hotspot_count=0
  print("Hotspot file: %s" % sys.argv[2])
  filter_list = np.genfromtxt(sys.argv[2],
                      dtype=[('x', np.int64), ('y', np.int64), ('value', np.int64)])
  filter_X, filter_X_idx = np.unique(filter_list['x'], return_inverse=True)
  filter_Y, filter_Y_idx = np.unique(filter_list['y'], return_inverse=True)
  print(filter_Y.shape + filter_X.shape)
  print(Y.shape + X.shape)
  filter_map = np.empty(filter_Y.shape + filter_X.shape)
  filter_map.fill(np.nan)
  filter_map[filter_Y_idx, filter_X_idx] = filter_list['value']
  for i in range(0, len(Y)):
      filter_j = 0
      inside_hotspot = 0
      for j in range(0, len(X)):
        if filter_j == 0:
          inside_hotspot = filter_map[i, 0]
          filter_j += 1
        elif filter_j >= len(filter_X):
          filter_map[i, len(filter_X)-1]
        else:
          #TODO: if X[j] is out of range from filter_X[filter_j-1] to filter_X[filter_j+1]
          if X[j] > filter_X[filter_j]:
            filter_j += 1
            if X[j] < filter_X[filter_j]:
              inside_hotspot = filter_map[i, filter_j-1] and filter_map[i, filter_j]
            elif X[j] > filter_X[filter_j]:
              inside_hotspot = 0
            else:
              inside_hotspot = filter_map[i, filter_j]
          else:
            inside_hotspot = filter_map[i, filter_j]
        #print "X[j]: %u\tfilter_X[filter_j]: %u\tinside_hotspot: %u" % (
        #    X[j], filter_X[filter_j], inside_hotspot)
        if inside_hotspot >= 1:
          hotspot_max = diff_ratio[i, j] if diff_ratio[i, j] > hotspot_max else hotspot_max
          hotspot_min = diff_ratio[i, j] if diff_ratio[i, j] < hotspot_min else hotspot_min
          hotspot_sum += float(diff_ratio[i, j])
          hotspot_count += 1
  print("Hotspot MAX:\t%.8f" % hotspot_max)
  print("Hotspot MIN:\t%.8f" % hotspot_min)
  print("Hotspot MEAN:\t%.8f" % (hotspot_sum / hotspot_count))
#plt.show()

