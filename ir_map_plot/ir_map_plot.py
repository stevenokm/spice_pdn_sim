#!/usr/bin/env python3

import sys
import matplotlib as mpl
mpl.use('Agg')
import matplotlib.pyplot as plt
import numpy as np

from numpy import ma,sqrt

regexp = r"\+\s+Nv._(\d+)_(\d+)\s+=\s+(.*)"
nominal_voltage = float(1.05)
stepping = 100

output = np.fromregex(sys.argv[1], regexp,
                    [('x', np.int64), ('y', np.int64), ('value', np.float64)])
np.savetxt('output.txt', output, fmt='%u_%u,%.9e')

X, X_idx = np.unique(output['x'], return_inverse=True)
Y, Y_idx = np.unique(output['y'], return_inverse=True)

vals_array = np.empty(Y.shape + X.shape)
# nan will happen in stack via point in different net intersection
vals_array.fill(np.nan)
#vals_array.fill(nominal_voltage)
vals_array[Y_idx, X_idx] = output['value']
# interpolate the 'nan' values
for i in range(0, len(Y)):
    for j in range(0, len(X)):
        if np.isnan(vals_array[i, j]):
            if j == 0:
              vals_array[i, j] = (vals_array[i, j+1] +
                    (vals_array[i, j+2] - vals_array[i, j+1]) * (X[j] - X[j+1]) / (X[j+2] - X[j+1]))
            elif j == len(X) - 1:
              vals_array[i, j] = (vals_array[i, j-2] +
                    (vals_array[i, j-1] - vals_array[i, j-2]) * (X[j] - X[j-2]) / (X[j-1] - X[j-2]))
            elif np.isnan(vals_array[i, j+1]):
              vals_array[i, j] = (vals_array[i, j-2] +
                    (vals_array[i, j-1] - vals_array[i, j-2]) * (X[j] - X[j-2]) / (X[j-1] - X[j-2]))
#            elif np.isnan(vals_array[i, j-1]):
#              vals_array[i, j] = (vals_array[i, j+1] +
#                    (vals_array[i, j+2] - vals_array[i, j+1]) * (X[j] - X[j+1]) / (X[j+2] - X[j+1]))
            else:
              vals_array[i, j] = (vals_array[i, j-1] +
                    (vals_array[i, j+1] - vals_array[i, j-1]) * (X[j] - X[j-1]) / (X[j+1] - X[j-1]))
for i in range(0, len(Y)):
    for j in range(len(X) - 1, -1, -1):
        if np.isnan(vals_array[i, j]):
            if j == 0:
              vals_array[i, j] = (vals_array[i, j+1] +
                    (vals_array[i, j+2] - vals_array[i, j+1]) * (X[j] - X[j+1]) / (X[j+2] - X[j+1]))
            elif j == len(X) - 1:
              vals_array[i, j] = (vals_array[i, j-2] +
                    (vals_array[i, j-1] - vals_array[i, j-2]) * (X[j] - X[j-2]) / (X[j-1] - X[j-2]))
            elif np.isnan(vals_array[i, j-1]):
              vals_array[i, j] = (vals_array[i, j+1] +
                    (vals_array[i, j+2] - vals_array[i, j+1]) * (X[j] - X[j+1]) / (X[j+2] - X[j+1]))
#            elif np.isnan(vals_array[i, j+1]):
#              vals_array[i, j] = (vals_array[i, j-2] +
#                    (vals_array[i, j-1] - vals_array[i, j-2]) * (X[j] - X[j-2]) / (X[j-1] - X[j-2]))
            else:
              vals_array[i, j] = (vals_array[i, j-1] +
                    (vals_array[i, j+1] - vals_array[i, j-1]) * (X[j] - X[j-1]) / (X[j+1] - X[j-1]))
f = open('voltage.txt', 'w')
for i in range(0, len(Y)):
    for j in range(0, len(X)):
        f.write('%8u %8u %.9e\n' % (X[j], Y[i], vals_array[i, j]))
f.close()

# effective voltage
eff_voltage = np.empty([len(Y)-1, len(X)])
eff_Y = Y[0:len(Y)-1:1]
#print len(Y)
#print len(eff_Y)
f = open('eff_voltage.txt', 'w')
for i in range(0, len(eff_Y)):
    for j in range(0, len(X)):
      eff_voltage[i, j] = abs(vals_array[i, j] - vals_array[i+1, j])
      f.write('%8u %8u %.9e\n' % (X[j], eff_Y[i], eff_voltage[i, j]))
f.close()
##vals_array = np.rot90(vals_array, 3)
##vals_array = np.transpose(vals_array)
#plt.figure()
#cmap=plt.cm.Reds
#Q = plt.pcolormesh(vals_array, cmap=cmap)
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

#for i in range(0, len(Y)):
#    for j in range(0, len(X)):
#        if vals_array[i, j] > nominal_voltage/2:
#            vals_array[i, j] = vals_array[i, j] - nominal_voltage
#        else:
#            vals_array[i, j] = 0
#for i in range(0, len(Y)):
#    for j in range(0, len(X)):
#        if vals_array[i, j] > nominal_voltage/2:
#            vals_array[i, j] = 0

upper_bound=0.015
print("Voltage Drop (Normalized):")
#voltage_nom = 1 - (np.absolute(vals_array - nominal_voltage/2) / nominal_voltage)
#voltage_nom = vals_array / nominal_voltage
#voltage_nom = np.absolute((vals_array / nominal_voltage) - 0.5)
voltage_nom = 0.5 - np.absolute((vals_array / nominal_voltage) - 0.5)
#voltage_nom = voltage_nom * 100
#voltage_nom = nominal_voltage/2 - np.absolute(vals_array - nominal_voltage/2)
print("MIN:\t%.8f"  % np.amin(voltage_nom))
print("MAX:\t%.8f"  % np.amax(voltage_nom))
print("MEAN:\t%.8f" % np.mean(voltage_nom))

hotspot_max=0
hotspot_min=sys.maxsize
hotspot_sum=0
hotspot_count=0

if len(sys.argv) >= 3:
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
          hotspot_max = voltage_nom[i, j] if voltage_nom[i, j] > hotspot_max else hotspot_max
          hotspot_min = voltage_nom[i, j] if voltage_nom[i, j] < hotspot_min else hotspot_min
          hotspot_sum += float(voltage_nom[i, j])
          hotspot_count += 1
else:
  f = open('voltage_hotspot.txt', 'w')
  for i in range(0, len(Y)):
      for j in range(0, len(X)):
        is_hotspot = 0
        if voltage_nom[i, j] >= upper_bound:
          hotspot_max = voltage_nom[i, j] if voltage_nom[i, j] > hotspot_max else hotspot_max
          hotspot_min = voltage_nom[i, j] if voltage_nom[i, j] < hotspot_min else hotspot_min
          hotspot_sum += float(voltage_nom[i, j])
          hotspot_count += 1
          is_hotspot = 1

        f.write('%8u %8u %u\n' % (X[j], Y[i], is_hotspot))
  f.close()

print("Hotspot MAX:\t%.8f" % hotspot_max)
print("Hotspot MIN:\t%.8f" % hotspot_min)
print("Hotspot MEAN:\t%.8f" % (hotspot_sum / hotspot_count))

fig = plt.figure(figsize=(16,10))
cmap=plt.get_cmap('hot')
#cmap=plt.get_cmap('gist_rainbow')
#upper_bound=np.amax(voltage_nom)
bounds = np.arange(0,
        upper_bound+upper_bound/10*2,
       upper_bound/10, np.float64)
#bounds = np.arange(-upper_bound,
#        upper_bound*2/20,
#       upper_bound*2/20, np.float64)
#bounds = np.arange(-upper_bound,
#        upper_bound+upper_bound*2/20,
#       upper_bound*2/20, np.float64)
#bounds = [0.0015, 0.0030, 0.0045, 0.0060, 0.0075,
#        0.0090, 0.0105, 0.0120, 0.0135, 0.0150, 0.0165]
norm = mpl.colors.BoundaryNorm(bounds, cmap.N)
ax = fig.add_subplot(1, 1, 1)
ax.set_title("Voltage Drop (Normalized)\nMin=%.8f\nMax=%.8f" % (np.amin(voltage_nom), np.amax(voltage_nom)))
ax.set_xlabel('X Position (nm)')
ax.set_ylabel('Y Position (nm)')
#Q = plt.quiver(X, Y, U, V, units='width')
#Q = plt.quiver(X, Y, U, V, C, units='inches', scale=1, cmap=cmap, norm=norm)
#qk = plt.quiverkey(Q, 0.9, 0.9, 2, r'$2 \frac{m}{s}$', labelpos='E',
#                   coordinates='figure')
#Q = plt.pcolormesh(voltage_nom, cmap=cmap, vmin=0, vmax=0.015)
im = ax.pcolormesh(X, Y, voltage_nom, cmap=cmap, norm=norm)
#print len(X), len(Y)
#plt.axis([0, len(X), 0, len(Y)])
ax.axis([np.min(X), np.max(X), np.min(Y), np.max(Y)])
fig.colorbar(im, ax=ax, cmap=cmap, norm=norm, boundaries=bounds, ticks=bounds)
#plt.colorbar(voltage_nom, cmap=cmap)
plt.tight_layout()
fig.savefig('voltage_nom_abs.png')

# voltage nom odd
fig = plt.figure(figsize=(16,10))
cmap=plt.get_cmap('hot')
upper_bound=0.015
bounds = np.arange(0,
        upper_bound+upper_bound/10*2,
       upper_bound/10, np.float64)
norm = mpl.colors.BoundaryNorm(bounds, cmap.N)
ax = fig.add_subplot(1, 1, 1)
voltage_nom_odd = voltage_nom[1:len(voltage_nom):2]
Y_odd = Y[1:len(Y):2]
ax.set_title("Voltage Drop (Normalized, Odd Rows)\nMin=%.8f\nMax=%.8f" % (np.amin(voltage_nom_odd), np.amax(voltage_nom_odd)))
ax.set_xlabel('X Position (nm)')
ax.set_ylabel('Y Position (nm)')
im = ax.pcolormesh(X, Y_odd, voltage_nom_odd, cmap=cmap, norm=norm)
ax.axis([np.min(X), np.max(X), np.min(Y_odd), np.max(Y_odd)])
fig.colorbar(im, ax=ax, cmap=cmap, norm=norm, boundaries=bounds, ticks=bounds)
plt.tight_layout()
fig.savefig('voltage_nom_abs_odd.png')

# voltage nom even
fig = plt.figure(figsize=(16,10))
cmap=plt.get_cmap('hot')
upper_bound=0.015
bounds = np.arange(0,
        upper_bound+upper_bound/10*2,
       upper_bound/10, np.float64)
norm = mpl.colors.BoundaryNorm(bounds, cmap.N)
ax = fig.add_subplot(1, 1, 1)
voltage_nom_even = voltage_nom[0:len(voltage_nom):2]
Y_even = Y[0:len(Y):2]
ax.set_title("Voltage Drop (Normalized, Even Rows)\nMin=%.8f\nMax=%.8f" % (np.amin(voltage_nom_even), np.amax(voltage_nom_even)))
ax.set_xlabel('X Position (nm)')
ax.set_ylabel('Y Position (nm)')
im = ax.pcolormesh(X, Y_even, voltage_nom_even, cmap=cmap, norm=norm)
ax.axis([np.min(X), np.max(X), np.min(Y_even), np.max(Y_even)])
fig.colorbar(im, ax=ax, cmap=cmap, norm=norm, boundaries=bounds, ticks=bounds)
plt.tight_layout()
fig.savefig('voltage_nom_abs_even.png')

#np.savetxt('output.txt', np.column_stack((X, Y, U, V)), fmt='%8u %8u %.9e %.9e')
#np.savetxt('output.txt', vals_array, fmt='%.9e')
#np.savetxt('voltage.txt', voltage_nom, fmt='%.9e')
#np.savetxt('voltage.txt', np.column_stack((X[X_idx], Y[Y_idx], voltage_nom[Y_idx, X_idx])), fmt='%8u %8u %.9e')
f = open('voltage_nom_abs.txt', 'w')
for i in range(0, len(Y)):
    for j in range(0, len(X)):
        f.write('%08u_%08u,%.9e\n' % (X[j], Y[i], voltage_nom[i, j]))
f.close()
#print vals_array

print("Effective Voltage Drop (Normalized):")
eff_voltage_nom = 1 - (eff_voltage / nominal_voltage)
print("MIN:\t%.8f"  % np.amin(eff_voltage_nom))
print("MAX:\t%.8f"  % np.amax(eff_voltage_nom))
print("MEAN:\t%.8f" % np.mean(eff_voltage_nom))

fig = plt.figure(figsize=(16,10))
cmap=plt.get_cmap('hot')
upper_bound=0.03
bounds = np.arange(0,
        upper_bound+upper_bound/10*2,
       upper_bound/10, np.float64)
norm = mpl.colors.BoundaryNorm(bounds, cmap.N)
ax = fig.add_subplot(1, 1, 1)
ax.set_title("Effective Voltage Drop (Normalized)\nMin=%.8f\nMax=%.8f" % (np.amin(eff_voltage_nom), np.amax(eff_voltage_nom)))
ax.set_xlabel('X Position (nm)')
ax.set_ylabel('Y Position (nm)')
im = ax.pcolormesh(X, eff_Y, eff_voltage_nom, cmap=cmap, norm=norm)
ax.axis([np.min(X), np.max(X), np.min(eff_Y), np.max(eff_Y)])
fig.colorbar(im, ax=ax, cmap=cmap, norm=norm, boundaries=bounds, ticks=bounds)
plt.tight_layout()
fig.savefig('eff_voltage_nom_abs.png')
f = open('eff_voltage_nom_abs.txt', 'w')
for i in range(0, len(eff_Y)):
    for j in range(0, len(X)):
        f.write('%08u_%08u,%.9e\n' % (X[j], eff_Y[i], eff_voltage_nom[i, j]))
f.close()

fig = plt.figure(figsize=(16,10))
cmap=plt.get_cmap('seismic')
#cmap=plt.get_cmap('hot')
ax = fig.add_subplot(1, 1, 1)
# 1st index (Y) direction gradient
#U = np.gradient(voltage_nom)[0]
U = np.zeros(Y.shape + X.shape)
U.fill(0)
# 2nd index (X) direction gradient
V = np.zeros(Y.shape + X.shape)
for i in range(0, len(Y)):
    for j in range(0, len(X)):
        if j == 0:
            V[i][j] = (voltage_nom[i][j+1] - voltage_nom[i][j]) / (X[j+1] - X[j]) * stepping
        elif j == len(X) - 1:
            V[i][j] = (voltage_nom[i][j] - voltage_nom[i][j-1]) / (X[j] - X[j-1]) * stepping
        else :
            V[i][j] = ((voltage_nom[i][j] - voltage_nom[i][j-1]) / (X[j] - X[j-1]) * stepping +
                    (voltage_nom[i][j+1] - voltage_nom[i][j]) / (X[j+1] - X[j]) * stepping) / 2
#V = np.gradient(voltage_nom)[1]
#print V
#V = np.abs(V)
f = open('voltage_nom_gradient_x.txt', 'w')
for i in range(0, len(Y)):
    for j in range(0, len(X)):
        f.write('%08u_%08u,%.9e\n' % (X[j], Y[i], V[i, j]))
f.close()
f = open('voltage_nom_gradient_y.txt', 'w')
for i in range(0, len(Y)):
    for j in range(0, len(X)):
        f.write('%08u_%08u,%.9e\n' % (X[j], Y[i], U[i, j]))
f.close()
#C = np.sqrt(U**2 + V**2)
#bounds = np.arange(0, np.amax(C)+np.amax(C)/20, np.amax(C)/20, np.float64)
C = V
upper_bound=0.00005
#upper_bound=np.percentile(np.abs(C),99)
bounds = np.arange(-upper_bound,
        upper_bound+upper_bound*2/20,
       upper_bound*2/20, np.float64)
#bounds = np.arange(-np.amax(np.abs(C)),
#        np.amax(np.abs(C))+np.amax(np.abs(C))*2/20,
#       np.amax(np.abs(C))*2/20, np.float64)
#bounds = np.arange(0,
#        upper_bound+upper_bound/10,
#       upper_bound/10, np.float64)
#print np.amin(C)
#print np.amax(C)
#print bounds
ax.set_title("Voltage Gradient (Normalized)\nMin=%.8f\nMax=%.8f" % (np.amin(C), np.amax(C)))
ax.set_xlabel('X Position (nm)')
ax.set_ylabel('Y Position (nm)')
norm = mpl.colors.BoundaryNorm(bounds, cmap.N)
#im = ax.quiver(X, Y, V, U, C, angles='xy', scale=2*stepping, cmap=cmap, norm=norm)
im = ax.pcolormesh(X, Y, C, cmap=cmap, norm=norm)
#Q = plt.quiver(U/C, V/C, C)
#ax.axis([1721200, 1721200, 1722200, 1722200])
#plt.axis([len(X)/2 - 10, len(X)/2 + 10 , len(Y)/2 - 10, len(Y)/2 + 10])
#plt.axis([0, len(X), 0, len(Y)])
ax.axis([np.min(X), np.max(X), np.min(Y), np.max(Y)])
fig.colorbar(im, ax=ax, cmap=cmap, norm=norm, boundaries=bounds, ticks=bounds)
plt.tight_layout()
fig.savefig('voltage_nom_gradient.png')

fig = plt.figure(figsize=(16,10))
cmap=plt.get_cmap('seismic')
ax = fig.add_subplot(1, 1, 1)
C_odd = C[1:len(C):2]
Y_odd = Y[1:len(Y):2]
ax.set_title("Voltage Gradient (Normalized, Odd Rows)\nMin=%.8f\nMax=%.8f" % (np.amin(C_odd), np.amax(C_odd)))
ax.set_xlabel('X Position (nm)')
ax.set_ylabel('Y Position (nm)')
norm = mpl.colors.BoundaryNorm(bounds, cmap.N)
im = ax.pcolormesh(X, Y_odd, C_odd, cmap=cmap, norm=norm)
ax.axis([np.min(X), np.max(X), np.min(Y_odd), np.max(Y_odd)])
fig.colorbar(im, ax=ax, cmap=cmap, norm=norm, boundaries=bounds, ticks=bounds)
plt.tight_layout()
fig.savefig('voltage_nom_gradient_odd.png')

#plt.show()

fig = plt.figure(figsize=(16,10))
cmap=plt.get_cmap('seismic')
ax = fig.add_subplot(1, 1, 1)
C_even = C[0:len(C):2]
Y_even = Y[0:len(Y):2]
ax.set_title("Voltage Gradient (Normalized, Even Rows)\nMin=%.8f\nMax=%.8f" % (np.amin(C_even), np.amax(C_even)))
ax.set_xlabel('X Position (nm)')
ax.set_ylabel('Y Position (nm)')
norm = mpl.colors.BoundaryNorm(bounds, cmap.N)
im = ax.pcolormesh(X, Y_even, C_even, cmap=cmap, norm=norm)
ax.axis([np.min(X), np.max(X), np.min(Y_even), np.max(Y_even)])
fig.colorbar(im, ax=ax, cmap=cmap, norm=norm, boundaries=bounds, ticks=bounds)
plt.tight_layout()
fig.savefig('voltage_nom_gradient_even.png')

#plt.show()
