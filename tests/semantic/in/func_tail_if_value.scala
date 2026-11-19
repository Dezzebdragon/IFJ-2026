import ifj26.*

def abs(a: Int): Int =
  if a < 0 then
    0 - a
  else
    a

def absd(a: Int): Double =
  if a < 0 then
    0.5
  else
    a

def inferred(a: Int) =
  if a < 0 then
    "neg"
  else
    "pos"

@main
def main(): Unit =
  val ok = 0
