#include <stdio.h>

int main(){
  int arr[100],high,low,mid,n,target;
  
  printf("Enter the no of elements: ");
  scanf("%d",&n);
  printf("Enter the elements[ascending order]: ");
  for(int i = 0;i<n;i++){
    scanf("%d",&arr[i]);
  }
  printf("Enter element you want to search: ");
  scanf("%d",&target);
  high = n-1;
  low = 0;
  while(high>=low){
    mid = (high+low)/2;
    if(arr[mid] == target){
      printf("the element %d is at index %d",arr[mid],mid+1);
      return 0;
    }
    else if(arr[mid]>target) high=mid-1;
    else  low = mid+1;
  }
  
  printf("the element is not in array");
  return 0;
}

