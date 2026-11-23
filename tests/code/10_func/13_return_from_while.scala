import ifj26.*

def find(): Int =
  var i = 0
  while i < 10 do
    if i == 4 then
      return i
    i = i + 1
  return -1

@main def main(): Unit =
  val r = find()
  print(r)
  print("\n")
