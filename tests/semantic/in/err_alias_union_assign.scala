import ifj26.*

type Scalar = Int | Double | String

def foo(x: Double | String): String =
  "x"

@main
def main(): Unit =
  var anything: Scalar = 5
  val d: Double | String = anything
