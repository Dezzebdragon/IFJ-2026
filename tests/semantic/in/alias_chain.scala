import ifj26.*

type A = Int | B
type B = String
type C = A

def f(a: C): A =
  a

@main
def main(): Unit =
  val ok = 0
