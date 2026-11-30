import eccodes
import numpy
import sys
template_id = eccodes.codes_grib_new_from_samples("regular_ll_sfc_grib2")
clone_id = eccodes.codes_clone(template_id)
attrs = {
    'latitudeOfFirstGridPointInDegrees': 90.0,
    'longitudeOfFirstGridPointInDegrees': 0.0,
    'latitudeOfLastGridPointInDegrees': -90.0,
    'longitudeOfLastGridPointInDegrees': 180.0,
    'jDirectionIncrementInDegrees': 0.12,
    'Nj': 1501,
    'iDirectionIncrementInDegrees': 0.12,
    'Ni': 1501
}
for key, value in attrs.items():
    eccodes.codes_set(clone_id, key, value)
numvals = attrs['Nj'] * attrs['Ni']
values = numpy.zeros((attrs['Nj'] * attrs['Ni'],))
values[0] = 12

#values = numpy.random.rand(numvals)
#values = (3.4, 0.6, 1.18, 0.98, 0.02)
#values = [15.77, 14.66]
#values = list(range(135, 7777))

eccodes.codes_set_values(clone_id, values)
maxv=eccodes.codes_get(clone_id, 'max')
minv=eccodes.codes_get(clone_id, 'min')
# print(minv,maxv)
assert minv == 0
assert maxv == 12
with open(sys.argv[1], 'wb') as fout:
    eccodes.codes_write(clone_id, fout)

eccodes.codes_release(clone_id)
eccodes.codes_release(template_id)

