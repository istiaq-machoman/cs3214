
a = u"\u0041"           # Latin Capital Letter A
ae = u"\u00C4"          # Latin Capital Letter A with Diaeresis (aka A umlaut)
combining_diaeresis = u"\u0308" # "put an umlaut over the previous letter"

print ("An example of the same grapheme expressed differently")
print ("Latin Capital Letter A with Diaeresis: ", ae)
print ("Latin Capital Letter A following by combining diaeresis: ", a + combining_diaeresis)

