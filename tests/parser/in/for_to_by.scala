import ifj26.*

@main def main(): Unit =
  val a = 1
  for i <- 1 to 10 by 2 do
    print(i)
  for j <- a + 1 to a * 2 do
    print(j)
