#!/usr/bin/env python3
import unicodedata

a = u"\u0041\u0308"
b = u"\u00C4"

print (f'The length of {a} is {len(a)} when using combining diaeresis')
print (f'The length of {b} is {len(b)} by itself')

# The normal form KC (NFKC) first applies the compatibility decomposition, 
# followed by the canonical composition.
if b == unicodedata.normalize("NFKC", a):
    print ("NFKC normalization of", a, "is", b)

#for form in ['NFC', 'NFKC', 'NFD', 'NFKD']:
#    nn = unicodedata.normalize(form, a)
#    print (a, "normalized with", form, "is", nn, "length", len(nn))

