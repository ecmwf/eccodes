import eccodes
import numpy

#print("ecCodes version "+eccodes.codes_get_api_version())
#print("ecCodes python "+eccodes.bindings_version)

template_id = eccodes.codes_grib_new_from_samples("regular_ll_sfc_grib2")
clone_id = eccodes.codes_clone(template_id)
attrs = {
    'latitudeOfFirstGridPointInDegrees': 90.0,
    'longitudeOfFirstGridPointInDegrees': 0.0,
    'latitudeOfLastGridPointInDegrees': -90.0,
    'longitudeOfLastGridPointInDegrees': 180.0,
    'jDirectionIncrementInDegrees': 45,
    'Nj': 5,
    'iDirectionIncrementInDegrees': 45,
    'Ni': 9,
}
for key, value in attrs.items():
    eccodes.codes_set(clone_id, key, value)
#print("Trying write with inferred dtype")

write_vals = numpy.array([
1, 1, 1, 1, 1, 1, 1, 1, 1,
2, 2, 2, 2, 2, 2, 2, 2, 2,
3, 3, 3, 3, 3, 3, 3, 3, 3,
4, 4, 4, 4, 4, 4, 4, 4, 4,
5, 5, 5, 5, 5, 5, 5, 5, 5,
])

#print("Values to be written: ", write_vals)
eccodes.codes_set_values(clone_id, write_vals)
read_vals = eccodes.codes_get_values(clone_id)
len = len(read_vals)
assert read_vals[0] == 1
assert read_vals[len-1] == 5

"""should not result in an array similar to [4.9e-324 4.9e-324 4.9e-324 ...]"""

#print("Values read back: ", read_vals, "\n") 
#print("Trying write with explicit dtype")
write_vals = numpy.array([
1, 1, 1, 1, 1, 1, 1, 1, 1,
2, 2, 2, 2, 2, 2, 2, 2, 2,
3, 3, 3, 3, 3, 3, 3, 3, 3,
4, 4, 4, 4, 4, 4, 4, 4, 4,
5, 5, 5, 5, 5, 5, 5, 5, 5,
], dtype=float)

#print("Values to be written: ", write_vals)
eccodes.codes_set_values(clone_id, write_vals)
read_vals = eccodes.codes_get_values(clone_id)
assert read_vals[0] == 1
assert read_vals[len-1] == 5

#print("Values read back: ", read_vals, "\n") 
eccodes.codes_release(clone_id)
eccodes.codes_release(template_id)
#print("Complete") 
