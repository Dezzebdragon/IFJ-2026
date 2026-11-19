import ifj26.*

@main
def main(): Unit =
  val limit = 10
  var sum = 0
  for i <- 0 until limit by 2 if i != 4 if i < 8 do
    sum = sum + i
